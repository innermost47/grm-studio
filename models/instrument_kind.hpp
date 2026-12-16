// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once

#include <array>
#include <cstddef>

#include "models/installation.hpp"
#include "models/limb_demand.hpp"

namespace grms
{
inline constexpr std::size_t KIND_DEMANDS_MAX = 4;

// a sort of instrument of the catalogue (constants/catalogue.hpp): what it asks of the body of the player who plays it,
// and how it installs before them, and whether its notes have a pitch (a shaker's, a kick's do not: the roll shows
// them as strokes across its whole height)
struct InstrumentKind
{
    const char* id = "";   // kept in a project's file
    const char* name = ""; // shown
    std::array<LimbDemand, KIND_DEMANDS_MAX> demands{};
    std::size_t demand_count = 0;
    const char* support = nullptr; // the stand that can hold it in place of a player's limbs, if one exists
    Installation installation{};
    bool pitched = false;
};
} // namespace grms
