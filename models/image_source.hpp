// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// Where a sound seems to come from once the walls it met are unfolded (scene/room/image_sources.hpp): the source
// mirrored across them, mirrored or not along each axis (an odd number of reflections across that axis' faces), and
// how many times it met each face, and the copy of the room it stands in. The direct sound is the image with no
// reflection.
#pragma once

#include <array>

#include "constants/rooms.hpp"
#include "models/image_copy.hpp"
#include "models/vector3.hpp"

namespace grms
{
struct ImageSource
{
    Vector3 position;                          // room frame, m
    std::array<bool, rooms::AXES> mirrored{};  // x, y, z
    std::array<int, rooms::FACES> hits{};      // by RoomFace
    ImageCopy copy;                            // the copy of the room it stands in
};
} // namespace grms
