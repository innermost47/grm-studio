// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// Directions spread evenly over the sphere, each standing for the same solid angle: the Fibonacci lattice (equal
// steps in z, the golden angle between two neighbours in azimuth; R. Swinbank, R. J. Purser, "Fibonacci grids: A novel
// approach to global modelling", Q. J. R. Meteorol. Soc. 132, 2006). Averages over all directions (a diffuse field, a
// source's radiated power) are means over these points.
#pragma once

#include <cmath>
#include <cstddef>
#include <numbers>
#include <vector>

#include "models/vector3.hpp"

namespace grms
{
class SphereSampling
{
public:
    static std::vector<Vector3> fibonacci(std::size_t count)
    {
        const double golden_angle = std::numbers::pi * (3.0 - std::sqrt(5.0));
        std::vector<Vector3> points(count);
        for (std::size_t i = 0; i < count; ++i)
        {
            const double z = 1.0 - (2.0 * static_cast<double>(i) + 1.0) / static_cast<double>(count);
            const double radius = std::sqrt(1.0 - z * z);
            const double azimuth = golden_angle * static_cast<double>(i);
            points[i] = {radius * std::cos(azimuth), radius * std::sin(azimuth), z};
        }
        return points;
    }
};
} // namespace grms
