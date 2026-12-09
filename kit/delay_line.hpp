// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// A delay line read at any delay, between samples by third-order Lagrange interpolation (four samples): a delay that
// slides plays the Doppler shift of a moving path. Allocated by prepare(), never on the audio thread; write and read
// allocate nothing.
#pragma once

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <vector>

namespace grms
{
class DelayLine
{
public:
    // holds delays up to `max_delay` samples
    void prepare(std::size_t max_delay)
    {
        std::size_t size = 1;
        while (size < max_delay + 4)
            size <<= 1;
        buffer_.assign(size, 0.0f);
        mask_ = size - 1;
        newest_ = 0;
    }

    void write(float sample)
    {
        newest_ = (newest_ + 1) & mask_;
        buffer_[newest_] = sample;
    }

    // the sample written `delay` samples ago (1 at least, as the interpolation reads one sample newer)
    double read(double delay) const
    {
        delay = std::clamp(delay, 1.0, static_cast<double>(mask_ - 3));
        const double whole = std::floor(delay);
        const double x = delay - whole;
        const auto i = static_cast<std::size_t>(whole);
        const double s0 = at(i - 1), s1 = at(i), s2 = at(i + 1), s3 = at(i + 2);
        // Lagrange through the samples at delays i - 1, i, i + 1, i + 2, evaluated at i + x
        return -x * (x - 1.0) * (x - 2.0) / 6.0 * s0 + (x + 1.0) * (x - 1.0) * (x - 2.0) / 2.0 * s1 -
               (x + 1.0) * x * (x - 2.0) / 2.0 * s2 + (x + 1.0) * x * (x - 1.0) / 6.0 * s3;
    }

    void clear() { std::fill(buffer_.begin(), buffer_.end(), 0.0f); }

private:
    double at(std::size_t delay) const { return buffer_[(newest_ - delay) & mask_]; }

    std::vector<float> buffer_;
    std::size_t mask_ = 0, newest_ = 0;
};
} // namespace grms
