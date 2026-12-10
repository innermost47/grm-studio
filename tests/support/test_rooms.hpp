// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// The rooms the room tests are run in: GRM Monolith's three sizes (2, 8 and 50 m wide, three quarters as deep, 0.35
// as high but 2.4 m at least), each in each finish (scene/room/room_finishes.hpp): Sabine times from about 0.06 s to
// 16 s.
#pragma once

#include <array>
#include <cstddef>
#include <string>
#include <vector>

#include "models/room_finish.hpp"
#include "models/shoebox_room.hpp"
#include "models/vector3.hpp"
#include "scene/room/room_finishes.hpp"

namespace grms::test
{
struct TestRoom
{
    std::string name;
    ShoeboxRoom room;
};

inline constexpr std::array<Vector3, 3> TEST_ROOM_SIZES{{{2.0, 1.5, 2.4}, {8.0, 6.0, 2.8}, {50.0, 37.5, 17.5}}};

inline std::string name_of(const Vector3& size, RoomFinish finish)
{
    const char* finishes[] = {"live", "studio", "dead"};
    return std::to_string(static_cast<int>(size.x)) + " m " + finishes[static_cast<int>(finish)];
}

// every size in every finish; `with_largest_live`: the 50 m live room too (about 16 s: long to play)
inline std::vector<TestRoom> test_rooms(bool with_largest_live)
{
    std::vector<TestRoom> rooms;
    for (std::size_t s = 0; s < TEST_ROOM_SIZES.size(); ++s)
        for (const RoomFinish finish : {RoomFinish::live, RoomFinish::studio, RoomFinish::dead})
        {
            if (!with_largest_live && s + 1 == TEST_ROOM_SIZES.size() && finish == RoomFinish::live)
                continue;
            rooms.push_back(
                {name_of(TEST_ROOM_SIZES[s], finish), RoomFinishes::finished(TEST_ROOM_SIZES[s], finish)});
        }
    return rooms;
}
} // namespace grms::test
