// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// The lips' motion read from a steady drone (models/didgeridoo/lip_motion.hpp): the frequency from the opening's
// upward crossings of its mean (interpolated between samples), over a whole number of cycles the fraction of time
// open, the widest opening, the mean flow, and the opening's harmonics (a single-bin DFT at each multiple of the
// frequency), their fall fitted in log-log as [F06] Eq. (8) states it; the mean pressure in the mouth.
#pragma once

#include <algorithm>
#include <cmath>
#include <complex>
#include <cstddef>
#include <numbers>
#include <span>

#include "models/didgeridoo/lip_motion.hpp"

namespace grms::didgeridoo
{
class LipMotionMeter
{
public:
    static constexpr int HARMONICS = 5;

    static LipMotion of(std::span<const double> area, std::span<const double> flow, std::span<const double> mouth,
                        double sample_rate)
    {
        LipMotion motion;
        if (area.size() < 2)
            return motion;
        double mean = 0.0;
        for (const double a : area)
            mean += a;
        mean /= static_cast<double>(area.size());
        double first = -1.0, last = -1.0;
        std::size_t first_index = 0, last_index = 0;
        int crossings = 0;
        for (std::size_t i = 1; i < area.size(); ++i)
            if (area[i - 1] < mean && area[i] >= mean)
            {
                const double at = static_cast<double>(i - 1) + (mean - area[i - 1]) / (area[i] - area[i - 1]);
                if (first < 0.0)
                {
                    first = at;
                    first_index = i;
                }
                last = at;
                last_index = i;
                ++crossings;
            }
        if (crossings < 2)
            return motion;
        motion.frequency = (crossings - 1) * sample_rate / (last - first);
        const std::span<const double> cycles = area.subspan(first_index, last_index - first_index);
        const std::span<const double> cycle_flow = flow.subspan(first_index, last_index - first_index);
        const std::span<const double> cycle_mouth = mouth.subspan(first_index, last_index - first_index);
        std::size_t open = 0;
        double flow_sum = 0.0, mouth_sum = 0.0;
        for (std::size_t i = 0; i < cycles.size(); ++i)
        {
            open += cycles[i] > 0.0 ? 1u : 0u;
            motion.peak_area = std::max(motion.peak_area, cycles[i]);
            flow_sum += cycle_flow[i];
            mouth_sum += cycle_mouth[i];
        }
        motion.open_fraction = static_cast<double>(open) / static_cast<double>(cycles.size());
        motion.mean_flow = flow_sum / static_cast<double>(cycles.size());
        motion.mouth_pressure = mouth_sum / static_cast<double>(cycles.size());
        // ln s_n = c + slope ln n, least squares over n = 1..HARMONICS
        double sx = 0.0, sy = 0.0, sxx = 0.0, sxy = 0.0;
        for (int n = 1; n <= HARMONICS; ++n)
        {
            std::complex<double> sum{};
            const double step = 2.0 * std::numbers::pi * n * motion.frequency / sample_rate;
            for (std::size_t i = 0; i < cycles.size(); ++i)
                sum += cycles[i] * std::polar(1.0, -step * static_cast<double>(i));
            const double x = std::log(static_cast<double>(n)), y = std::log(std::abs(sum));
            sx += x;
            sy += y;
            sxx += x * x;
            sxy += x * y;
        }
        motion.harmonic_slope = (HARMONICS * sxy - sx * sy) / (HARMONICS * sxx - sx * sx);
        return motion;
    }
};
} // namespace grms::didgeridoo
