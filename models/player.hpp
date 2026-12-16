// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once

#include <string>

#include "models/player_hands.hpp"
#include "models/pose.hpp"
#include "models/posture.hpp"

namespace grms
{
// a musician of the project: their name, their hands, where they sit or stand in the room and which way they face
// (their stand installed around them: session/players/stand_layout.hpp)
struct Player
{
    std::string name;
    PlayerHands hands;
    Pose place;
    Posture posture = Posture::seated;

    bool operator==(const Player&) const = default;
};
} // namespace grms
