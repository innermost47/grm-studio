// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// Writes 32-bit float WAV files (format 3, IEEE float), with as many channels as the buffer.
#pragma once

#include <bit>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <limits>
#include <stdexcept>

#include "models/audio_buffer.hpp"

namespace grms
{
class WavWriter
{
public:
    static void write(const std::filesystem::path& path, const AudioBuffer& buffer)
    {
        check(buffer);
        const std::size_t frames = buffer.frames();
        const auto count = static_cast<std::uint16_t>(buffer.channels.size());
        const auto rate = static_cast<std::uint32_t>(buffer.sample_rate);
        const auto data_bytes = static_cast<std::uint32_t>(frames * count * sizeof(float));

        std::ofstream file(path, std::ios::binary);
        if (!file)
            throw std::runtime_error("cannot write " + path.string());
        file.write("RIFF", 4);
        put(file, static_cast<std::uint32_t>(HEADER_BYTES + data_bytes));
        file.write("WAVEfmt ", 8);
        put(file, std::uint32_t{16});                                               // fmt chunk size
        put(file, std::uint16_t{3});                                                // IEEE float
        put(file, count);                                                           // channels
        put(file, rate);                                                            // frames per second
        put(file, static_cast<std::uint32_t>(rate * count * sizeof(float)));        // bytes per second
        put(file, static_cast<std::uint16_t>(count * sizeof(float)));              // block align
        put(file, std::uint16_t{32});                                               // bits per sample
        file.write("data", 4);
        put(file, data_bytes);
        for (std::size_t n = 0; n < frames; ++n)
            for (const auto& channel : buffer.channels)
                put(file, channel[n]);
        file.close();
        if (!file)
            throw std::runtime_error("cannot write " + path.string());
    }

private:
    static_assert(std::endian::native == std::endian::little, "WAV files are little endian, as the targets are");

    static constexpr std::uint32_t HEADER_BYTES = 36; // the RIFF size counts from "WAVE" to the samples

    static void check(const AudioBuffer& buffer)
    {
        if (buffer.channels.empty() || buffer.channels.size() > std::numeric_limits<std::uint16_t>::max())
            throw std::invalid_argument("a WAV file needs between 1 and 65535 channels");
        for (const auto& channel : buffer.channels)
            if (channel.size() != buffer.frames())
                throw std::invalid_argument("the channels of a WAV file have one length");
        if (!(buffer.sample_rate >= 1.0) || buffer.sample_rate > std::numeric_limits<std::uint32_t>::max() ||
            buffer.sample_rate != static_cast<double>(static_cast<std::uint32_t>(buffer.sample_rate)))
            throw std::invalid_argument("a WAV file needs a whole, positive sample rate");
        const double bytes = static_cast<double>(buffer.frames()) * static_cast<double>(buffer.channels.size()) *
                             sizeof(float);
        if (bytes + HEADER_BYTES > std::numeric_limits<std::uint32_t>::max())
            throw std::invalid_argument("a WAV file holds less than 4 GiB");
    }

    template <class T>
    static void put(std::ofstream& file, T value)
    {
        file.write(reinterpret_cast<const char*>(&value), sizeof(T));
    }
};
} // namespace grms
