// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once

#include "models/instrument_kind.hpp"

namespace grms
{
// an instrument of a player's stand as its planner sees it (modules/players/stand_planner.hpp): its sort, and whether
// it stands on its support
struct StandEntry
{
    const InstrumentKind* kind = nullptr;
    bool supported = false;
};
} // namespace grms
