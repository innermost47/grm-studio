// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// The maxima and minima of an impedance's magnitude over a band, as [S07] reads them on a measured spectrum: each
// extremum found on a grid, then refined (golden section), each maximum's sharpness from the points where it has
// fallen by sqrt 2 (bisection). The impedance is any callable from a frequency (Hz) to a magnitude.
#pragma once

#include <cmath>
#include <cstddef>
#include <vector>

#include "models/impedance_peak.hpp"

namespace grms
{
class ImpedancePeaks
{
public:
    // the maxima between `low` and `high` (Hz), the grid `step` (Hz) finer than the narrowest peak
    template <class Magnitude>
    static std::vector<ImpedancePeak> maxima(const Magnitude& magnitude, double low, double high, double step)
    {
        std::vector<ImpedancePeak> found;
        for (const double f : extrema(magnitude, low, high, step, true))
        {
            const double top = magnitude(f), half = top / std::sqrt(2.0);
            const double below = crossing(magnitude, f, f - step * WIDTH_SEARCH, half, step);
            const double above = crossing(magnitude, f, f + step * WIDTH_SEARCH, half, step);
            found.push_back({f, top, f / (above - below)});
        }
        return found;
    }

    // the frequencies of the minima between `low` and `high` (Hz)
    template <class Magnitude>
    static std::vector<double> minima(const Magnitude& magnitude, double low, double high, double step)
    {
        return extrema(magnitude, low, high, step, false);
    }

private:
    static constexpr int REFINEMENTS = 60;
    // how far a peak's half-power points are searched, in grid steps per side (a peak twice as wide as that is not
    // one the grid would call a peak)
    static constexpr double WIDTH_SEARCH = 400.0;

    template <class Magnitude>
    static std::vector<double> extrema(const Magnitude& magnitude, double low, double high, double step, bool maxima)
    {
        const double sign = maxima ? 1.0 : -1.0;
        const auto value = [&](double f) { return sign * magnitude(f); };
        std::vector<double> found;
        double before = value(low), here = value(low + step);
        for (double f = low + step; f + step <= high; f += step)
        {
            const double after = value(f + step);
            if (here > before && here >= after)
                found.push_back(refined(value, f - step, f + step));
            before = here;
            here = after;
        }
        return found;
    }

    // the top of a single hump between a and b (golden section)
    template <class Value>
    static double refined(const Value& value, double a, double b)
    {
        const double ratio = (std::sqrt(5.0) - 1.0) / 2.0;
        double x1 = b - ratio * (b - a), x2 = a + ratio * (b - a);
        double v1 = value(x1), v2 = value(x2);
        for (int i = 0; i < REFINEMENTS; ++i)
        {
            if (v1 < v2)
            {
                a = x1;
                x1 = x2;
                v1 = v2;
                x2 = a + ratio * (b - a);
                v2 = value(x2);
            }
            else
            {
                b = x2;
                x2 = x1;
                v2 = v1;
                x1 = b - ratio * (b - a);
                v1 = value(x1);
            }
        }
        return 0.5 * (a + b);
    }

    // where the magnitude, falling from `top` towards `limit`, crosses `level` (the first crossing on the grid, then
    // bisection)
    template <class Magnitude>
    static double crossing(const Magnitude& magnitude, double top, double limit, double level, double step)
    {
        const double direction = limit > top ? 1.0 : -1.0;
        double inside = top;
        for (double f = top + direction * step; direction * (limit - f) >= 0.0; f += direction * step)
        {
            if (magnitude(f) < level)
            {
                double outside = f;
                for (int i = 0; i < REFINEMENTS; ++i)
                {
                    const double middle = 0.5 * (inside + outside);
                    (magnitude(middle) < level ? outside : inside) = middle;
                }
                return 0.5 * (inside + outside);
            }
            inside = f;
        }
        return limit;
    }
};
} // namespace grms
