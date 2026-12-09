// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// The time after which a room's reflections are heard as a diffuse tail (constants/rooms.hpp, [LKW12] eq. (14)), from
// the arrival of the direct sound: the image sources are rendered up to it, the tail takes over from it.
#pragma once

#include "constants/rooms.hpp"
#include "models/shoebox_room.hpp"

namespace grms
{
class MixingTime
{
public:
    static double perceptual(const ShoeboxRoom& room) // s
    {
        const double volume = room.size.x * room.size.y * room.size.z;
        return rooms::MIXING_TIME_PER_VOLUME * volume + rooms::MIXING_TIME_INTERCEPT;
    }
};
} // namespace grms
