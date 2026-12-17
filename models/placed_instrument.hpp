// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once

#include <cstddef>
#include <string>
#include <vector>

#include "models/ghost_choice.hpp"
#include "models/instrument_body.hpp"
#include "models/pose.hpp"

namespace grms
{
// an instrument in the room, of any kind: what it is and what is composed for it (its body), where it stands and
// faces (its player facing its x axis), who plays it (one of the project's players), what its roll shows of each
// other instrument
struct PlacedInstrument
{
    std::string name; // as its player and the cards call it
    InstrumentBody body;
    Pose pose;
    std::size_t player = 0;
    std::vector<GhostChoice> others; // by instrument index (missing: nearby)

    bool operator==(const PlacedInstrument&) const = default;
};
} // namespace grms
