// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once

#include "models/handpan/settings.hpp"
#include "models/player_hands.hpp"
#include "models/pose.hpp"

namespace grms::handpan
{
// a hand pan in the room: what the player chose, where it stands and faces (its player facing its x axis), who plays
// it
struct PlacedHandPan
{
    Settings settings;
    Pose pose;
    PlayerHands player{};

    bool operator==(const PlacedHandPan&) const = default;
};
} // namespace grms::handpan
