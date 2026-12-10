// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// What a session opens with (session/studio_session.hpp): the room, its air, the head heard through, the sound
// card's rate and block, the threads the audio thread shares the room with and the share of each block the room may
// take (studio settings), the listener, the players and the instruments standing in the room (each played by one of
// them: a player may play several hand pans), and the piece the conductor directs (models/conductor.hpp) at its tempo.
#pragma once

#include <cstddef>
#include <string>
#include <vector>

#include "constants/session.hpp"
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
struct StudioSetup
{
    std::string room_name; // as the studio tells it
    ShoeboxRoom room;
    AirConditions air;
    ListenerHead head = ListenerHead::kemar;
    double sample_rate = 0.0;
    int block = 0;                // samples the sound card asks for at a time, at most
    std::size_t threads = 1;      // the audio thread and its helpers
    double scene_share = session::SCENE_SHARE_DEFAULT; // of each block, to the room
    std::size_t path_budget = session::PATH_BUDGET_DEFAULT; // the whole scene's, within the time given
    Pose listener;
    std::vector<PlayerHands> players{PlayerHands{}};
    std::vector<handpan::PlacedHandPan> hand_pans;
    Conductor conductor;
    double tempo = transport::TEMPO_DEFAULT; // BPM

    bool operator==(const StudioSetup&) const = default;
};
} // namespace grms
