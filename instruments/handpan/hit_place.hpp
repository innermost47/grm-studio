// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// Where on its field a hit drawn on the roll sits (GRM Hand Pan's RollGeometry): the centre of its circle, the hit's
// (x, y) being in the room its circle has inside the field's. What the player sees is what the finger strikes.
#pragma once

#include <algorithm>

#include "constants/handpan/parts.hpp"
#include "models/touch_point.hpp"

namespace grms::handpan
{
class HitPlace
{
public:
    // a hit's circle radius, of its field's
    static double hit_fraction(double size)
    {
        return HIT_RADIUS_MIN + std::clamp(size, 0.0, 1.0) * (HIT_RADIUS_MAX - HIT_RADIUS_MIN);
    }

    // where on the field (in its radius) a hit of `size` drawn at (x, y) sits
    static TouchPoint field_place(double x, double y, double size)
    {
        const double room = 1.0 - hit_fraction(size);
        return {std::clamp(x, -1.0, 1.0) * room, std::clamp(y, -1.0, 1.0) * room};
    }
};
} // namespace grms::handpan
