// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// Measures a sound, rendered or recorded, in the time domain: its peak, its rms, where it starts, whether it holds
// only finite samples.
#pragma once

#include <algorithm>
#include <cmath>
#include <optional>
#include <span>

#include "constants/audio.hpp"
#include "models/audio_buffer.hpp"

namespace grms
{
class LevelMeter
{
public:
    static float peak(std::span<const float> samples)
    {
        float peak = 0.0f;
        for (const float s : samples)
            peak = std::max(peak, std::fabs(s));
        return peak;
    }

    // the peak over every channel
    static float peak(const AudioBuffer& buffer)
    {
        float result = 0.0f;
        for (const auto& channel : buffer.channels)
            result = std::max(result, peak(channel));
        return result;
    }

    static double rms(std::span<const float> samples)
    {
        if (samples.empty())
            return 0.0;
        double sum = 0.0;
        for (const float s : samples)
            sum += static_cast<double>(s) * s;
        return std::sqrt(sum / static_cast<double>(samples.size()));
    }

    // when the sound first rises above a share of its peak, in seconds; nothing for silence. The threshold is a float,
    // as the samples are (the instruments' calibrations were measured so)
    static std::optional<double> onset(std::span<const float> samples, double sample_rate,
                                       double fraction = audio::ONSET_FRACTION)
    {
        const float threshold = static_cast<float>(fraction) * peak(samples);
        if (!(threshold > 0.0f))
            return std::nullopt;
        const auto first = std::find_if(samples.begin(), samples.end(),
                                        [threshold](float s) { return std::fabs(s) > threshold; });
        return static_cast<double>(first - samples.begin()) / sample_rate;
    }

    static bool finite(std::span<const float> samples)
    {
        return std::all_of(samples.begin(), samples.end(), [](float s) { return std::isfinite(s); });
    }

    static bool finite(const AudioBuffer& buffer)
    {
        return std::all_of(buffer.channels.begin(), buffer.channels.end(),
                           [](const auto& channel) { return finite(channel); });
    }

    // an amplitude in dB (dBFS for samples), silence very low rather than -inf
    static double decibels(double amplitude) { return 20.0 * std::log10(std::fabs(amplitude) + audio::LEVEL_FLOOR); }
};
} // namespace grms
