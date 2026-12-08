// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// WAV files: what is written is read back exactly, every channel; the formats recorders write (16- and 24-bit PCM,
// WAVE_FORMAT_EXTENSIBLE, extra chunks, a data size past the end of the file) are read; wrong input is refused.
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <stdexcept>
#include <string>
#include <vector>

#include "kit/wav_reader.hpp"
#include "kit/wav_writer.hpp"
#include "support/test_report.hpp"

using namespace grms;

namespace
{
const std::filesystem::path FILE_PATH = std::filesystem::temp_directory_path() / "grms_test_wav.wav";

// a WAV file written byte by byte, as another program would
class RawWav
{
public:
    template <class T>
    RawWav& put(T value)
    {
        const auto* p = reinterpret_cast<const unsigned char*>(&value);
        bytes_.insert(bytes_.end(), p, p + sizeof(T));
        return *this;
    }
    RawWav& tag(const char* text)
    {
        bytes_.insert(bytes_.end(), text, text + 4);
        return *this;
    }
    RawWav& put24(std::int32_t value)
    {
        for (int shift = 0; shift < 24; shift += 8)
            bytes_.push_back(static_cast<unsigned char>((value >> shift) & 0xFF));
        return *this;
    }
    // the header up to the data chunk: plain format (16-byte fmt) or extensible (40-byte fmt)
    RawWav& header(std::uint16_t encoding, std::uint16_t channels, std::uint16_t bits, bool extensible)
    {
        const auto block = static_cast<std::uint16_t>(channels * bits / 8);
        tag("RIFF").put(std::uint32_t{0}).tag("WAVE").tag("fmt ").put(std::uint32_t{extensible ? 40u : 16u});
        put(std::uint16_t{extensible ? std::uint16_t{0xFFFE} : encoding}).put(channels).put(std::uint32_t{48000});
        put(std::uint32_t{48000u * block}).put(block).put(bits);
        if (extensible)
        {
            put(std::uint16_t{22}).put(bits).put(std::uint32_t{3}).put(encoding);
            for (int i = 0; i < 14; ++i)
                bytes_.push_back(0); // the rest of the sub-format GUID
        }
        return *this;
    }
    void save() const
    {
        std::ofstream out(FILE_PATH, std::ios::binary);
        out.write(reinterpret_cast<const char*>(bytes_.data()), static_cast<std::streamsize>(bytes_.size()));
    }

private:
    std::vector<unsigned char> bytes_;
};

void check_round_trip(test::TestReport& report)
{
    AudioBuffer written{{{0.0f, 0.5f, -1.0f, 0.25f}, {1e-7f, -0.75f, 0.125f, 1.0f}}, 44100.0};
    WavWriter::write(FILE_PATH, written);
    const AudioBuffer read = WavReader::read(FILE_PATH);
    report.expect(read.sample_rate == 44100.0, "the sample rate is read back");
    report.expect(read.channels == written.channels, "every channel is read back exactly");
    report.expect_near(read.seconds(), 4.0 / 44100.0, 1e-12, "the length in seconds");
}

void check_pcm(test::TestReport& report)
{
    RawWav pcm16;
    pcm16.header(1, 2, 16, false).tag("data").put(std::uint32_t{8});
    pcm16.put(std::int16_t{16384}).put(std::int16_t{-32768}).put(std::int16_t{-16384}).put(std::int16_t{32767});
    pcm16.save();
    const AudioBuffer a = WavReader::read(FILE_PATH);
    report.expect(a.channels.size() == 2 && a.frames() == 2, "16-bit PCM: two channels of two frames");
    report.expect(a.channels[0] == std::vector<float>{0.5f, -0.5f} &&
                      a.channels[1] == std::vector<float>{-1.0f, 32767.0f / 32768.0f},
                  "16-bit PCM: the samples, scaled to [-1, 1)");

    RawWav pcm24;
    pcm24.header(1, 1, 24, true).tag("data").put(std::uint32_t{9}).put24(4194304).put24(-8388608).put24(-1);
    pcm24.save();
    const AudioBuffer b = WavReader::read(FILE_PATH);
    report.expect(b.channels.size() == 1 && b.channels[0] == std::vector<float>{0.5f, -1.0f, -1.0f / 8388608.0f},
                  "24-bit PCM in an extensible file: the samples, sign extended");
}

void check_recorders(test::TestReport& report)
{
    RawWav file;
    file.header(3, 1, 32, true);
    file.tag("LIST").put(std::uint32_t{3}).put(std::uint8_t{1}).put(std::uint8_t{2}).put(std::uint8_t{3});
    file.put(std::uint8_t{0}); // the padding byte of an odd chunk
    file.tag("data").put(std::uint32_t{1000}).put(0.25f).put(-0.5f);
    file.save();
    const AudioBuffer read = WavReader::read(FILE_PATH);
    report.expect(read.channels.size() == 1 && read.channels[0] == std::vector<float>{0.25f, -0.5f},
                  "an extra odd chunk is skipped, a data size past the end of the file is cut to what is there");
}

template <class Action>
bool refused(Action action)
{
    try
    {
        action();
    }
    catch (const std::exception&)
    {
        return true;
    }
    return false;
}

void check_refusals(test::TestReport& report)
{
    report.expect(refused([] { WavWriter::write(FILE_PATH, AudioBuffer{{{0.0f}, {0.0f, 0.0f}}, 48000.0}); }),
                  "channels of different lengths are refused");
    report.expect(refused([] { WavWriter::write(FILE_PATH, AudioBuffer{{{0.0f}}, 44100.5}); }),
                  "a sample rate that is not whole is refused");
    report.expect(refused([] { WavWriter::write(FILE_PATH, AudioBuffer{{}, 48000.0}); }), "no channel is refused");
    {
        std::ofstream out(FILE_PATH, std::ios::binary);
        out << "not a wav file at all";
    }
    report.expect(refused([] { WavReader::read(FILE_PATH); }), "a file that is not a WAV file is refused");
    RawWav pcm8;
    pcm8.header(1, 1, 8, false).tag("data").put(std::uint32_t{1}).put(std::uint8_t{128});
    pcm8.save();
    report.expect(refused([] { WavReader::read(FILE_PATH); }), "an encoding that is not read is refused");
}
} // namespace

int main()
{
    test::TestReport report("wav");
    check_round_trip(report);
    check_pcm(report);
    check_recorders(report);
    check_refusals(report);
    std::filesystem::remove(FILE_PATH);
    return report.finish();
}
