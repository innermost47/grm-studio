// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once

#include "models/handpan/settings.hpp"
#include <cstddef>

#include "models/pose.hpp"

namespace grms::handpan
{
// a hand pan in the room: what the player chose, where it stands and faces (its player facing its x axis), who plays
// it (models/studio_setup.hpp: one of the session's players)
struct PlacedHandPan
{
    Settings settings;
    Pose pose;
    std::size_t player = 0;

    bool operator==(const PlacedHandPan&) const = default;
};
} // namespace grms::handpan
