// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// Measures a sound, rendered or recorded, in the frequency domain: the level of one frequency over a window
// (Goertzel, Hann window), the strongest frequency in a band, the floor a peak stands above. A Hann-windowed Goertzel
// sums a tone of amplitude A over N samples to A N / 4: its level is 20 log10(A N / 4).
#pragma once

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <numbers>
#include <span>
#include <stdexcept>
#include <vector>

#include "constants/audio.hpp"
#include "models/spectral_peak.hpp"

namespace grms
{
class SpectrumProbe
{
public:
    // the samples must outlive the probe
    SpectrumProbe(std::span<const float> samples, double sample_rate) : samples_(samples), rate_(sample_rate) {}

    // the level (dB, relative) of `frequency` in the window [start, start + length) seconds
    double level(double frequency, double start, double length) const
    {
        const auto first = static_cast<std::size_t>(std::max(0.0, start) * rate_);
        const auto count = static_cast<std::size_t>(length * rate_);
        if (count < 2)
            throw std::invalid_argument("a spectral window needs two samples at least");
        const double w = 2.0 * std::numbers::pi * frequency / rate_;
        const double span = static_cast<double>(count - 1);
        double re = 0.0, im = 0.0;
        for (std::size_t n = 0; n < count && first + n < samples_.size(); ++n)
        {
            const double t = static_cast<double>(n);
            // the Hann window: 2 pi n multiplied out before the division, as the instruments measured with it did
            const double sample = (0.5 - 0.5 * std::cos(2.0 * std::numbers::pi * t / span)) * samples_[first + n];
            re += sample * std::cos(w * t);
            im -= sample * std::sin(w * t);
        }
        return 10.0 * std::log10(re * re + im * im + audio::LEVEL_FLOOR);
    }

    // the strongest frequency in [low, high] Hz over the window, searched in steps of a quarter of its resolution
    SpectralPeak strongest(double low, double high, double start, double length) const
    {
        const double step = 0.25 / length;
        SpectralPeak best{low, level(low, start, length)};
        for (double f = low + step; f <= high; f += step)
            if (const double l = level(f, start, length); l > best.level)
                best = {f, l};
        return best;
    }

    // the median level over [low, high] Hz, in steps of the window's resolution
    double floor(double low, double high, double start, double length) const
    {
        std::vector<double> levels;
        for (double f = low; f <= high; f += 1.0 / length)
            levels.push_back(level(f, start, length));
        if (levels.empty())
            throw std::invalid_argument("a spectral floor needs a band");
        const auto middle = levels.begin() + static_cast<std::ptrdiff_t>(levels.size() / 2);
        std::nth_element(levels.begin(), middle, levels.end());
        return *middle;
    }

private:
    std::span<const float> samples_;
    double rate_;
};
} // namespace grms
