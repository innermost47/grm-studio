// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// A room's length stepped, by its arrows or its handle: finer in a small place (10 cm up to 5 m, 50 cm up to 20 m,
// 1 m beyond, constants/ui/room_creator.hpp).
#pragma once

#include <cmath>
#include <cstddef>

#include "constants/ui/room_creator.hpp"

namespace grms::ui
{
class RoomSteps
{
public:
    // the step of a length's band
    static double step_of(double length)
    {
        std::size_t band = 0;
        while (band + 1 < room_creator::STEPS.size() && length >= room_creator::STEP_LIMITS[band] - 1e-9)
            ++band;
        return room_creator::STEPS[band];
    }

    // `length` moved by `step` steps of its band, on the band's grid (0 steps: rounded onto it)
    static double stepped(double length, int step)
    {
        const double size = step_of(length);
        return std::round((length + step * size) / size) * size;
    }
};
} // namespace grms::ui
