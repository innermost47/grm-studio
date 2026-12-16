// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once

#include <cstddef>
#include <string>
#include <vector>

#include "models/ghost_choice.hpp"
#include "models/handpan/hand_pan_part.hpp"
#include "models/handpan/settings.hpp"
#include "models/pose.hpp"

namespace grms::handpan
{
// a hand pan in the room: what the player chose, where it stands and faces (its player facing its x axis), who plays
// it (models/studio_setup.hpp: one of the session's players), the parts composed for it (the conductor's sections
// say which plays when, models/conductor.hpp)
struct PlacedHandPan
{
    std::string name; // as its player and the cards call it
    Settings settings;
    Pose pose;
    std::size_t player = 0;
    std::vector<HandPanPart> parts;
    std::vector<GhostChoice> others; // what its roll shows of each other instrument, by index (missing: nearby)

    bool operator==(const PlacedHandPan&) const = default;
};
} // namespace grms::handpan
