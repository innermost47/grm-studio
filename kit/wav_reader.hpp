// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// Reads WAV files, every channel: 16- or 24-bit PCM, or 32-bit float, plain or WAVE_FORMAT_EXTENSIBLE (what most
// recorders write).
#pragma once

#include <bit>
#include <cstdint>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <stdexcept>
#include <string>
#include <vector>

#include "models/audio_buffer.hpp"

namespace grms
{
class WavReader
{
public:
    static AudioBuffer read(const std::filesystem::path& path)
    {
        std::ifstream file(path, std::ios::binary);
        if (!file)
            throw std::runtime_error("cannot read " + path.string());
        const std::string name = path.string();
        expect_tag(file, "RIFF", name + " is not a RIFF file");
        get<std::uint32_t>(file);
        expect_tag(file, "WAVE", name + " is not a WAVE file");

        Format format;
        char tag[4];
        while (file.read(tag, 4))
        {
            const auto size = get<std::uint32_t>(file);
            if (std::memcmp(tag, "fmt ", 4) == 0)
                format = read_format(file, size);
            else if (std::memcmp(tag, "data", 4) == 0)
                return read_samples(file, size, format, name);
            else
                skip(file, size);
        }
        throw std::runtime_error(name + " has no data chunk");
    }

private:
    static_assert(std::endian::native == std::endian::little, "WAV files are little endian, as the targets are");

    static constexpr std::uint16_t PCM = 1, IEEE_FLOAT = 3, EXTENSIBLE = 0xFFFE;

    struct Format
    {
        std::uint16_t encoding = 0;
        std::uint16_t channels = 0;
        std::uint32_t sample_rate = 0;
        std::uint16_t bits = 0;
    };

    static Format read_format(std::ifstream& file, std::uint32_t size)
    {
        Format format;
        format.encoding = get<std::uint16_t>(file);
        format.channels = get<std::uint16_t>(file);
        format.sample_rate = get<std::uint32_t>(file);
        get<std::uint32_t>(file); // bytes per second
        get<std::uint16_t>(file); // block align
        format.bits = get<std::uint16_t>(file);
        std::uint32_t read = 16;
        if (format.encoding == EXTENSIBLE && size >= 40)
        {
            get<std::uint16_t>(file); // extension size
            get<std::uint16_t>(file); // valid bits
            get<std::uint32_t>(file); // channel mask
            format.encoding = get<std::uint16_t>(file); // the sub-format GUID starts with the encoding
            read = 26;
        }
        skip(file, size - read);
        return format;
    }

    static AudioBuffer read_samples(std::ifstream& file, std::uint32_t size, const Format& format,
                                    const std::string& name)
    {
        const bool is_float = format.encoding == IEEE_FLOAT && format.bits == 32;
        const bool is_pcm = format.encoding == PCM && (format.bits == 16 || format.bits == 24);
        if (!(is_float || is_pcm) || format.channels == 0 || format.sample_rate == 0)
            throw std::runtime_error(name + ": only 16- or 24-bit PCM and 32-bit float WAV files are read");

        // a recorder that stopped early may leave a data size larger than what follows it
        const auto start = file.tellg();
        file.seekg(0, std::ios::end);
        const auto available = static_cast<std::uint64_t>(file.tellg() - start);
        file.seekg(start);
        const std::size_t bytes_per_sample = format.bits / 8u;
        const std::size_t frame_bytes = bytes_per_sample * format.channels;
        const std::size_t frames = static_cast<std::size_t>(std::min<std::uint64_t>(size, available)) / frame_bytes;

        std::vector<unsigned char> bytes(frames * frame_bytes);
        file.read(reinterpret_cast<char*>(bytes.data()), static_cast<std::streamsize>(bytes.size()));

        AudioBuffer buffer;
        buffer.sample_rate = format.sample_rate;
        buffer.channels.assign(format.channels, std::vector<float>(frames));
        const unsigned char* at = bytes.data();
        for (std::size_t n = 0; n < frames; ++n)
            for (auto& channel : buffer.channels)
            {
                channel[n] = decode(at, format.bits, is_float);
                at += bytes_per_sample;
            }
        return buffer;
    }

    static float decode(const unsigned char* at, std::uint16_t bits, bool is_float)
    {
        if (is_float)
        {
            float value;
            std::memcpy(&value, at, sizeof value);
            return value;
        }
        if (bits == 16)
        {
            std::int16_t value;
            std::memcpy(&value, at, sizeof value);
            return static_cast<float>(value) / 32768.0f;
        }
        // 24 bits: three bytes, sign extended through the top byte of a 32-bit word
        const auto word = static_cast<std::uint32_t>(at[0] << 8 | at[1] << 16 | at[2] << 24);
        return static_cast<float>(static_cast<std::int32_t>(word) / 256) / 8388608.0f;
    }

    static void expect_tag(std::ifstream& file, const char* expected, const std::string& error)
    {
        char tag[4];
        if (!file.read(tag, 4) || std::memcmp(tag, expected, 4) != 0)
            throw std::runtime_error(error);
    }

    // a chunk's remaining bytes, and its padding byte when its size is odd
    static void skip(std::ifstream& file, std::uint32_t size) { file.seekg(size + (size & 1u), std::ios::cur); }

    template <class T>
    static T get(std::ifstream& file)
    {
        T value{};
        file.read(reinterpret_cast<char*>(&value), sizeof(T));
        return value;
    }
};
} // namespace grms
