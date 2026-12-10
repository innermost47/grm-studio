// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// A shoebox room finished from GRM Monolith's three finishes (materials of constants/room_materials.hpp [V08]): live
// (hard walls and ceiling, a wooden floor), as a studio (plasterboard, carpet, fissured ceiling tiles) or dead
// (rockwool panels, carpet, fibre absorbers).
#pragma once

#include <cstddef>

#include "models/room_face.hpp"
#include "models/room_finish.hpp"
#include "models/shoebox_room.hpp"
#include "models/surface_material_id.hpp"
#include "models/vector3.hpp"

namespace grms
{
class RoomFinishes
{
public:
    // a room of `size` (m), finished
    static ShoeboxRoom finished(const Vector3& size, RoomFinish finish)
    {
        SurfaceMaterialId walls = SurfaceMaterialId::hard_surface, floor = SurfaceMaterialId::wood_16mm,
                          ceiling = SurfaceMaterialId::hard_surface;
        if (finish == RoomFinish::studio)
        {
            walls = SurfaceMaterialId::plasterboard;
            floor = SurfaceMaterialId::carpet_tufted;
            ceiling = SurfaceMaterialId::ceiling_fissured_tile;
        }
        else if (finish == RoomFinish::dead)
        {
            walls = SurfaceMaterialId::rockwool_panels;
            floor = SurfaceMaterialId::carpet_tufted;
            ceiling = SurfaceMaterialId::ceiling_fibre_absorber;
        }
        ShoeboxRoom room;
        room.size = size;
        for (const RoomFace face : {RoomFace::back, RoomFace::front, RoomFace::right, RoomFace::left})
            room.faces[static_cast<std::size_t>(face)] = walls;
        room.faces[static_cast<std::size_t>(RoomFace::floor)] = floor;
        room.faces[static_cast<std::size_t>(RoomFace::ceiling)] = ceiling;
        return room;
    }
};
} // namespace grms
