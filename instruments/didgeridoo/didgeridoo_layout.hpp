// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// How a didgeridoo stands before its player and where it sounds from (constants/didgeridoo/player.hpp). Its frame
// starts at the mouth end, at the player's lips, x along its bore towards the open end, y to the left, z square to the
// bore on the player's side: the bore descends from the lips down to the floor, never steeper than MOST_SLOPE, leaning
// on its support when it is too short to reach the floor so; it sounds from its open end and from the player's nose.
#pragma once

#include <algorithm>
#include <array>
#include <cmath>

#include "constants/angles.hpp"
#include "constants/didgeridoo/player.hpp"
#include "models/pose.hpp"

namespace grms::didgeridoo
{
class DidgeridooLayout
{
public:
    static constexpr int POINTS = 2;
    static constexpr int OPEN_END = 0, NOSE = 1;

    // degrees below level the bore of `length` m descends from lips `lips` m above the floor
    static double slope(double length, double lips)
    {
        if (length <= 0.0 || lips <= 0.0)
            return 0.0;
        return std::min(MOST_SLOPE, std::asin(std::min(1.0, lips / length)) / angles::RADIANS_PER_DEGREE);
    }

    // whether that bore's open end stays above the floor, leaning on its support
    static bool supported(double length, double lips)
    {
        return lips > length * std::sin(MOST_SLOPE * angles::RADIANS_PER_DEGREE);
    }

    // the open end, then the nose, in its frame
    static std::array<Pose, POINTS> points(double length)
    {
        return {Pose{{length, 0.0, 0.0}}, Pose{{0.0, 0.0, NOSE_ABOVE_LIPS}}};
    }
};
} // namespace grms::didgeridoo
