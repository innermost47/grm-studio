// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// Which unfolded copy of the room an image source stands in (scene/room/image_sources.hpp): k along each axis, the
// room itself being (0, 0, 0). It names the image whatever the source's and the listener's places: when they move,
// the image of a copy moves with them and stays the same reflection.
#pragma once

#include <array>

#include "constants/rooms.hpp"

namespace grms
{
struct ImageCopy
{
    std::array<int, rooms::AXES> index{}; // x, y, z

    bool operator==(const ImageCopy&) const = default;
};
} // namespace grms
