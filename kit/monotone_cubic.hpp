// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// A smooth curve through values given at evenly spaced points: piecewise cubic Hermite, with the slopes of F. N.
// Fritsch, J. Butland, "A method for constructing local monotone piecewise cubic interpolants", SIAM J. Sci. Stat.
// Comput. 5(2), 1984 (the harmonic mean of the neighbouring secants, zero at a local extremum): it passes through every
// value, its slope is continuous (no corner), and it never leaves the range of two neighbouring values (no overshoot).
// Its slope is zero at both ends, so it joins a value held beyond them without a corner; or, periodic, the values loop
// (the last joins the first as any two neighbours do).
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
        return hermite(y0, y1, slope(values, i), slope(values, i + 1), t);
    }

    // the curve through `values` looping every values.size() positions, at any position
    static double periodic(std::span<const double> values, double position)
    {
        const auto n = static_cast<long long>(values.size());
        const double floor = std::floor(position);
        const double t = position - floor;
        const auto i = static_cast<long long>(floor);
        const auto at = [&](long long k) { return values[static_cast<std::size_t>(((k % n) + n) % n)]; };
        return between(at(i - 1), at(i), at(i + 1), at(i + 2), t);
    }

    // the curve from y0 to y1 at t (0 to 1), its slopes from the values before and after them
    static double between(double before, double y0, double y1, double after, double t)
    {
        return hermite(y0, y1, secant_mean(before, y0, y1), secant_mean(y0, y1, after), t);
    }

private:
    static double hermite(double y0, double y1, double m0, double m1, double t)
    {
        const double t2 = t * t, t3 = t2 * t;
        return (2.0 * t3 - 3.0 * t2 + 1.0) * y0 + (t3 - 2.0 * t2 + t) * m0 + (-2.0 * t3 + 3.0 * t2) * y1 +
               (t3 - t2) * m1;
    }

    // the slope at the middle of three values: zero at a local extremum, the harmonic mean of the two secants otherwise
    static double secant_mean(double before, double middle, double after)
    {
        const double left = middle - before, right = after - middle;
        if (left * right <= 0.0)
            return 0.0;
        return 2.0 * left * right / (left + right);
    }

    static double slope(std::span<const double> values, std::size_t i)
    {
        if (i == 0 || i + 1 == values.size())
            return 0.0;
        return secant_mean(values[i - 1], values[i], values[i + 1]);
    }
};
} // namespace grms
