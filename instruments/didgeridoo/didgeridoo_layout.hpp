// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// Where a didgeridoo sounds from, in its own frame (x along its axis towards the open end, y to the left, z up): the
// open end at the origin, resting on the floor; the player's nose behind the mouth end, the bore rising to it by
// `mouth_rise` along its length.
#pragma once

#include <array>
#include <cmath>

#include "constants/didgeridoo/player.hpp"
#include "models/pose.hpp"

namespace grms::didgeridoo
{
class DidgeridooLayout
{
public:
    static constexpr int POINTS = 2;
    static constexpr int OPEN_END = 0, NOSE = 1;

    static std::array<Pose, POINTS> points(double length, double mouth_rise = MOUTH_RISE)
    {
        const double run = std::sqrt(length * length - mouth_rise * mouth_rise);
        return {Pose{}, Pose{{-run, 0.0, mouth_rise + NOSE_ABOVE_LIPS}}};
    }
};
} // namespace grms::didgeridoo
