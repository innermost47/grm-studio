// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// A flat face of a place (models/room_mesh.hpp): its corners in the room frame, counter-clockwise as seen from inside
// the place (so that its normal, by the right hand, points inside), and the material it is built from.
#pragma once

#include <vector>

#include "models/surface_material_id.hpp"
#include "models/vector3.hpp"

namespace grms
{
struct RoomPolygon
{
    std::vector<Vector3> corners; // m, at least three, in one plane
    SurfaceMaterialId material = SurfaceMaterialId::hard_surface;

    bool operator==(const RoomPolygon&) const = default;
};
} // namespace grms
