// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// A shoebox room: its inside spans 0 to `size` on each axis of the room frame (x, y, z up), each face built from its
// own material (indexed by models/room_face.hpp), part of the floor furnished (constants/room_materials.hpp).
#pragma once

#include <array>

#include "constants/rooms.hpp"
#include "models/surface_material_id.hpp"
#include "models/vector3.hpp"

namespace grms
{
struct ShoeboxRoom
{
    Vector3 size;                                           // m
    std::array<SurfaceMaterialId, rooms::FACES> faces{};    // by RoomFace
    double furnished_share = 0.0;                           // of the floor, 0 to 1

    bool operator==(const ShoeboxRoom&) const = default;
};
} // namespace grms
