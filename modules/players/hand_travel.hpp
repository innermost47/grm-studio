// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// The time a hand takes to touch a target after touching another (constants/reach.hpp): Fitts' law [F54] [MK92],
// MT = a + b log2(2A / W), A the distance between the two, W the width of the target. A target that lies under the
// hand already (A at most W / 2) asks for no travel.
#pragma once

#include <cmath>

#include "constants/reach.hpp"
#include "models/vector3.hpp"

namespace grms
{
class HandTravel
{
public:
    // seconds from a touch at `from` to one on a target `width` wide at `to` (m)
    static double seconds(const Vector3& from, const Vector3& to, double width)
    {
        const double dx = to.x - from.x, dy = to.y - from.y, dz = to.z - from.z;
        return seconds(std::sqrt(dx * dx + dy * dy + dz * dz), width);
    }

    // seconds to cover `distance` to a target `width` wide (m)
    static double seconds(double distance, double width)
    {
        if (width <= 0.0 || 2.0 * distance <= width)
            return 0.0;
        return reach::FITTS_INTERCEPT + reach::FITTS_SLOPE * std::log2(2.0 * distance / width);
    }
};
} // namespace grms
