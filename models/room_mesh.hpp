// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// A place as its faces (ticket 36): any flat faces closing it, each of its own material. What the room is drawn as,
// what a place of any shape will be heard from, what a mesh loaded will give (scene/geometry/room_meshes.hpp).
#pragma once

#include <vector>

#include "models/room_polygon.hpp"

namespace grms
{
struct RoomMesh
{
    std::vector<RoomPolygon> faces;

    bool operator==(const RoomMesh&) const = default;
};
} // namespace grms
