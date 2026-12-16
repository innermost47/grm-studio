// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// A dimension of the body for no one in particular (constants/body.hpp): the men and the women measured taken
// together, half and half. The mixture's mean is the mean of the two medians (each population about symmetric), its
// variance the mean of the two variances plus the square of half the gap between the medians; the spread is its
// standard deviation over its mean, in metres.
#pragma once

#include <cmath>

#include "constants/body.hpp"
#include "models/body_dimension.hpp"
#include "models/measured.hpp"

namespace grms
{
class AverageBody
{
public:
    static Measured of(const BodyDimension& d)
    {
        const double mean = 0.5 * (d.men_median + d.women_median);
        const double half_gap = 0.5 * (d.men_median - d.women_median);
        const double sd = std::sqrt(0.5 * (d.men_sd * d.men_sd + d.women_sd * d.women_sd) + half_gap * half_gap);
        return {mean * body::METRES_PER_INCH, sd / mean};
    }

    // the value alone, m
    static double metres(const BodyDimension& d) { return of(d).value; }
};
} // namespace grms
