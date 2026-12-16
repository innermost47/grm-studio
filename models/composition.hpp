// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once

#include <string>
#include <vector>

#include "models/conductor.hpp"
#include "models/handpan/hand_pan_part.hpp"
#include "models/handpan/placed_hand_pan.hpp"
#include "models/player.hpp"
#include "models/shoebox_room.hpp"

namespace grms
{
// what is composed: the conductor's sections and every instrument's parts (by the session's order), changed together
// (a variant copies the parts it plays) and undone together; and who plays (Anthony, 16/12/2026: an instrument added
// or taken away undone as the rest): the players, and each hand pan as it stands (its parts are `parts`); and the room
// they play in (ticket 36: built while composing, undone as the rest)
struct Composition
{
    Conductor conductor;
    std::vector<std::vector<handpan::HandPanPart>> parts;
    std::vector<Player> players{};
    std::vector<handpan::PlacedHandPan> hand_pans{}; // without their parts
    ShoeboxRoom room{};
    std::string room_name{};

    bool operator==(const Composition&) const = default;
};
} // namespace grms
