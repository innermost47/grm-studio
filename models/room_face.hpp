// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// The six faces of a shoebox room, two per axis of the room (models/shoebox_room.hpp): the face at 0 first, then the
// face at the room's size. Looking along x, y = 0 is on the right.
#pragma once

#include <cstddef>

namespace grms
{
enum class RoomFace : std::size_t
{
    back,    // x = 0
    front,   // x = size.x
    right,   // y = 0
    left,    // y = size.y
    floor,   // z = 0
    ceiling, // z = size.z
};
} // namespace grms
