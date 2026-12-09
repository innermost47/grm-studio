// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// The rooms the room tests are run in: GRM Monolith's three sizes (2, 8 and 50 m wide, three quarters as deep, 0.35
// as high but 2.4 m at least), each finished live (hard walls and ceiling, wooden floor), as a studio (plasterboard,
// carpet, fissured tiles) or dead (rockwool panels, carpet, fibre absorbers): Sabine times from about 0.06 s to 16 s.
#pragma once

#include <array>
#include <cstddef>
#include <string>
#include <vector>

#include "models/room_face.hpp"
#include "models/shoebox_room.hpp"
#include "models/surface_material_id.hpp"
#include "models/vector3.hpp"

namespace grms::test
{
struct TestRoom
{
    std::string name;
    ShoeboxRoom room;
};

enum class Finish
{
    live,
    studio,
    dead,
};

inline constexpr std::array<Vector3, 3> TEST_ROOM_SIZES{{{2.0, 1.5, 2.4}, {8.0, 6.0, 2.8}, {50.0, 37.5, 17.5}}};

inline ShoeboxRoom finished(const Vector3& size, Finish finish)
{
    SurfaceMaterialId walls = SurfaceMaterialId::hard_surface, floor = SurfaceMaterialId::wood_16mm,
                      ceiling = SurfaceMaterialId::hard_surface;
    if (finish == Finish::studio)
    {
        walls = SurfaceMaterialId::plasterboard;
        floor = SurfaceMaterialId::carpet_tufted;
        ceiling = SurfaceMaterialId::ceiling_fissured_tile;
    }
    else if (finish == Finish::dead)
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

inline std::string name_of(const Vector3& size, Finish finish)
{
    const char* finishes[] = {"live", "studio", "dead"};
    return std::to_string(static_cast<int>(size.x)) + " m " + finishes[static_cast<int>(finish)];
}

// every size in every finish; `with_largest_live`: the 50 m live room too (about 16 s: long to play)
inline std::vector<TestRoom> test_rooms(bool with_largest_live)
{
    std::vector<TestRoom> rooms;
    for (std::size_t s = 0; s < TEST_ROOM_SIZES.size(); ++s)
        for (const Finish finish : {Finish::live, Finish::studio, Finish::dead})
        {
            if (!with_largest_live && s + 1 == TEST_ROOM_SIZES.size() && finish == Finish::live)
                continue;
            rooms.push_back({name_of(TEST_ROOM_SIZES[s], finish), finished(TEST_ROOM_SIZES[s], finish)});
        }
    return rooms;
}
} // namespace grms::test
