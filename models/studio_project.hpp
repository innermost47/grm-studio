// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// What a project is, what its file keeps (session/project/project_file.hpp): the room and its name, its air, the head
// heard through, the listener, the players and the instruments standing in the room (each played by one of them: a
// player may play several hand pans, each with its parts), and the piece the conductor directs (models/conductor.hpp)
// at its tempo. Not the machine it plays on (models/studio_setup.hpp).
#pragma once

#include <string>
#include <vector>

#include "constants/transport.hpp"
#include "models/air_conditions.hpp"
#include "models/conductor.hpp"
#include "models/handpan/placed_hand_pan.hpp"
#include "models/listener_head.hpp"
#include "models/player_hands.hpp"
#include "models/pose.hpp"
#include "models/shoebox_room.hpp"

namespace grms
{
struct StudioProject
{
    std::string room_name; // as the studio tells it
    ShoeboxRoom room;
    AirConditions air;
    ListenerHead head = ListenerHead::kemar;
    Pose listener;
    std::vector<PlayerHands> players{PlayerHands{}};
    std::vector<handpan::PlacedHandPan> hand_pans;
    Conductor conductor;
    double tempo = transport::TEMPO_DEFAULT; // BPM

    bool operator==(const StudioProject&) const = default;
};
} // namespace grms
