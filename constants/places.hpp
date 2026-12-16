// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// The places offered to start from when a project begins (ticket 36), the first the studio's own (constants/session.hpp)
// for those who want to compose at once. Their sizes are choices, not measurements of a given room; each is a shoebox
// finished from the measured materials of constants/room_materials.hpp [V08], within the sizes a shoebox can take
// (constants/rooms.hpp, constants/room_tail.hpp).
#pragma once

#include <array>

#include "constants/session.hpp"
#include "models/place_preset.hpp"

namespace grms::places
{
inline constexpr std::array<PlacePreset, 5> PRESETS{{
    {session::FIRST_ROOM_NAME, "Treated walls, carpet: close and clear", session::FIRST_ROOM_SIZE, RoomFinish::studio},
    {"Rehearsal room", "Bare walls: the band as it hears itself", {6.0, 5.0, 3.0}, RoomFinish::live},
    {"Vocal booth", "Absorbers everywhere: dry", {3.0, 3.0, 2.4}, RoomFinish::dead},
    {"Live room", "A tall, hard room that rings", {12.0, 9.0, 4.5}, RoomFinish::live},
    {"Hall", "A large hard hall, a long tail", {40.0, 25.0, 15.0}, RoomFinish::live},
}};
} // namespace grms::places
