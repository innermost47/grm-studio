// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// Whether an instrument can join a player's stand (session/players/stand_editor.hpp, session/studio_session.hpp), and
// why not: their body has no limb left for one of its demands (modules/players/stand_planner.hpp), or the machine
// hears no more points in the room (scene/time_budget.hpp; Anthony, 16/12/2026: the "+" says why it is off).
#pragma once

#include <cstddef>

namespace grms
{
struct Admission
{
    enum class Refused
    {
        none,
        body,  // `demand` of the instrument finds no limb left
        reach, // installed beside the rest, out of reach of the player's shoulders
        room  // the machine hears no more points
    };

    Refused refused = Refused::none;
    std::size_t demand = 0;

    bool admitted() const { return refused == Refused::none; }
};
} // namespace grms
