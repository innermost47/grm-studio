// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// A smooth curve through values given at evenly spaced points: piecewise cubic Hermite, with the slopes of F. N.
// Fritsch, J. Butland, "A method for constructing local monotone piecewise cubic interpolants", SIAM J. Sci. Stat.
// Comput. 5(2), 1984 (the harmonic mean of the neighbouring secants, zero at a local extremum): it passes through every
// value, its slope is continuous (no corner), and it never leaves the range of two neighbouring values (no overshoot).
// Its slope is zero at both ends, so it joins a value held beyond them without a corner.
#pragma once

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <span>

namespace grms
{
class MonotoneCubic
{
public:
    // the curve through `values` (at positions 0, 1, 2...) at `position`, held beyond the first and the last
    static double at(std::span<const double> values, double position)
    {
        const std::size_t last = values.size() - 1;
        if (position <= 0.0)
            return values.front();
        if (position >= static_cast<double>(last))
            return values[last];
        const auto i = static_cast<std::size_t>(std::floor(position));
        const double t = position - static_cast<double>(i);
        const double y0 = values[i], y1 = values[i + 1];
        const double m0 = slope(values, i), m1 = slope(values, i + 1);
        const double t2 = t * t, t3 = t2 * t;
        return (2.0 * t3 - 3.0 * t2 + 1.0) * y0 + (t3 - 2.0 * t2 + t) * m0 + (-2.0 * t3 + 3.0 * t2) * y1 +
               (t3 - t2) * m1;
    }

private:
    static double slope(std::span<const double> values, std::size_t i)
    {
        if (i == 0 || i + 1 == values.size())
            return 0.0;
        const double before = values[i] - values[i - 1], after = values[i + 1] - values[i];
        if (before * after <= 0.0)
            return 0.0;
        return 2.0 * before * after / (before + after);
    }
};
} // namespace grms
