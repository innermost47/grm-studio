// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// What tells the two ears apart: the time difference (ITD) and the level difference (ILD). The ITD is the lag that
// best aligns one ear with the other (the largest magnitude of their cross-correlation), taken from the whole of both
// signals: a threshold on each ear's onset is fooled by the pre-ringing of linear-phase responses on the quieter ear.
#pragma once

#include <cmath>
#include <cstddef>
#include <span>

#include "kit/level_meter.hpp"

namespace grms
{
class InterauralProbe
{
public:
    // how many samples the right ear lags behind the left (negative when the right ear hears first), searched within
    // +/- `max_lag` samples
    static long lag(std::span<const float> left, std::span<const float> right, std::size_t max_lag)
    {
        const auto n = static_cast<long>(left.size()), m = static_cast<long>(right.size());
        const auto limit = static_cast<long>(max_lag);
        long best_lag = 0;
        double best = -1.0;
        for (long k = -limit; k <= limit; ++k) // right[t + k] against left[t]
        {
            double sum = 0.0;
            for (long t = 0; t < n; ++t)
                if (t + k >= 0 && t + k < m)
                    sum += static_cast<double>(left[static_cast<std::size_t>(t)]) *
                           static_cast<double>(right[static_cast<std::size_t>(t + k)]);
            if (std::fabs(sum) > best)
            {
                best = std::fabs(sum);
                best_lag = k;
            }
        }
        return best_lag;
    }

    // the same in seconds
    static double time_difference(std::span<const float> left, std::span<const float> right, std::size_t max_lag,
                                  double sample_rate)
    {
        return static_cast<double>(lag(left, right, max_lag)) / sample_rate;
    }

    // how much louder the left ear is than the right, in dB (RMS of the whole signals)
    static double level_difference(std::span<const float> left, std::span<const float> right)
    {
        return LevelMeter::decibels(LevelMeter::rms(left)) - LevelMeter::decibels(LevelMeter::rms(right));
    }
};
} // namespace grms
