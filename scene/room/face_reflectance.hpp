// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// What each face of a room keeps of the intensity it reflects, 1 - alpha (alpha its random-incidence absorption
// coefficient, scene/room/room_absorption.hpp), at each frequency of a grid: worked out once for a room, read by every
// reflection designed on that grid (scene/room/wall_reflection.hpp).
#pragma once

#include <array>
#include <cstddef>
#include <span>
#include <vector>

#include "constants/rooms.hpp"
#include "models/room_face.hpp"
#include "models/shoebox_room.hpp"
#include "scene/room/room_absorption.hpp"

namespace grms
{
class FaceReflectance
{
public:
    FaceReflectance(const ShoeboxRoom& room, std::span<const double> frequencies)
    {
        for (std::size_t face = 0; face < rooms::FACES; ++face)
        {
            kept_[face].resize(frequencies.size());
            for (std::size_t bin = 0; bin < frequencies.size(); ++bin)
                kept_[face][bin] = 1.0 - RoomAbsorption::of_face(room, static_cast<RoomFace>(face), frequencies[bin]);
        }
    }

    double kept(std::size_t face, std::size_t bin) const { return kept_[face][bin]; }

private:
    std::array<std::vector<double>, rooms::FACES> kept_;
};
} // namespace grms
