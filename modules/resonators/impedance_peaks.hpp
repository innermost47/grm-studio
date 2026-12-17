// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// The maxima and minima of an impedance's magnitude over a band, as [S07] reads them on a measured spectrum: each
// extremum found on a grid, then refined (golden section), each maximum's sharpness from the points where it has
// fallen by sqrt 2 (bisection). The impedance is any callable from a frequency (Hz) to a magnitude. The grid is even,
// or its step grows with the frequency (models/grid_step.hpp) as peaks widen.
#pragma once

#include <cmath>
#include <cstddef>
#include <vector>

#include "models/grid_step.hpp"
#include "models/impedance_peak.hpp"

namespace grms
{
class ImpedancePeaks
{
public:
    // the maxima between `low` and `high` (Hz), the grid's `step` finer than the narrowest peak
    template <class Magnitude>
    static std::vector<ImpedancePeak> maxima(const Magnitude& magnitude, double low, double high, GridStep step)
    {
        std::vector<ImpedancePeak> found;
        for (const double f : extrema(magnitude, low, high, step, true))
        {
            const double top = magnitude(f), half = top / std::sqrt(2.0), width = step.at(f) * WIDTH_SEARCH;
            const double below = crossing(magnitude, f, f - width, half, step);
            const double above = crossing(magnitude, f, f + width, half, step);
            found.push_back({f, top, f / (above - below)});
        }
        return found;
    }

    // the maxima as the grid itself shows them, nothing more computed: near a resonance 1 / |Z|^2 is a parabola in f,
    // a (f - f0)^2 + c, whose vertex is the peak and whose c / a is its half width squared (its half-power points)
    template <class Magnitude>
    static std::vector<ImpedancePeak> humps(const Magnitude& magnitude, double low, double high, GridStep step)
    {
        std::vector<ImpedancePeak> found;
        double f0 = low, f1 = low + step.at(low);
        double y0 = inverse_power(magnitude(f0)), y1 = inverse_power(magnitude(f1));
        for (double f2 = f1 + step.at(f1); f2 <= high; f2 = f1 + step.at(f1))
        {
            const double y2 = inverse_power(magnitude(f2));
            if (y1 < y0 && y1 <= y2)
            {
                // the parabola through the three points: y = y1 + b (f - f1) + a (f - f1)^2
                const double h0 = f0 - f1, h2 = f2 - f1;
                const double a = (y0 * h2 - y2 * h0 - y1 * (h2 - h0)) / (h0 * h2 * (h0 - h2));
                const double b = (y2 - y1 - a * h2 * h2) / h2;
                const double top = f1 - b / (2.0 * a), c = y1 - b * b / (4.0 * a);
                if (a > 0.0 && c > 0.0)
                    found.push_back({top, 1.0 / std::sqrt(c), top / (2.0 * std::sqrt(c / a))});
            }
            f0 = f1;
            f1 = f2;
            y0 = y1;
            y1 = y2;
        }
        return found;
    }

    // on an even grid of `step` Hz
    template <class Magnitude>
    static std::vector<ImpedancePeak> maxima(const Magnitude& magnitude, double low, double high, double step)
    {
        return maxima(magnitude, low, high, GridStep{step});
    }

    // the frequencies of the minima between `low` and `high` (Hz)
    template <class Magnitude>
    static std::vector<double> minima(const Magnitude& magnitude, double low, double high, GridStep step)
    {
        return extrema(magnitude, low, high, step, false);
    }

    template <class Magnitude>
    static std::vector<double> minima(const Magnitude& magnitude, double low, double high, double step)
    {
        return minima(magnitude, low, high, GridStep{step});
    }

private:
    static constexpr int REFINEMENTS = 60;

    static double inverse_power(double magnitude) { return 1.0 / (magnitude * magnitude); }
    // how far a peak's half-power points are searched, in grid steps per side (a peak twice as wide as that is not
    // one the grid would call a peak)
    static constexpr double WIDTH_SEARCH = 400.0;

    template <class Magnitude>
    static std::vector<double> extrema(const Magnitude& magnitude, double low, double high, GridStep step, bool maxima)
    {
        const double sign = maxima ? 1.0 : -1.0;
        const auto value = [&](double f) { return sign * magnitude(f); };
        std::vector<double> found;
        double f = low + step.at(low);
        double before = value(low), here = value(f);
        for (double next = f + step.at(f); next <= high; next = f + step.at(f))
        {
            const double after = value(next);
            // bracketed by a step below (on an even grid, the point before) and the point after
            if (here > before && here >= after)
                found.push_back(refined(value, f - step.at(f), next));
            f = next;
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
    static double crossing(const Magnitude& magnitude, double top, double limit, double level, GridStep step)
    {
        const double direction = limit > top ? 1.0 : -1.0;
        double inside = top;
        for (double f = top + direction * step.at(top); direction * (limit - f) >= 0.0; f += direction * step.at(f))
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
