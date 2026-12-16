// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// The limbs a player's stand leaves each instrument they play (modules/players/stand_planner.hpp), in the order they
// play them. Made on the message thread, read on the audio thread
#pragma once

#include <vector>

#include "models/limb_set.hpp"

namespace grms
{
struct StandLimbs
{
    std::vector<LimbSet> instruments;

    bool operator==(const StandLimbs&) const = default;
};
} // namespace grms
