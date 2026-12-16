// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once

#include <cstddef>
#include <optional>
#include <vector>

#include "models/limb_set.hpp"

namespace grms
{
// which limbs of a player meet each demand of each instrument of their stand (modules/players/stand_planner.hpp), or
// the instrument and the demand no limb was left for
struct StandPlan
{
    std::vector<std::vector<LimbSet>> limbs; // by instrument of the stand, by demand of its kind
    struct Refusal
    {
        std::size_t instrument = 0;
        std::size_t demand = 0;
    };
    std::optional<Refusal> refused;

    // the limbs an instrument plays with
    LimbSet of(std::size_t instrument) const
    {
        LimbSet all;
        if (instrument < limbs.size())
            for (const LimbSet set : limbs[instrument])
                all = all.joined(set);
        return all;
    }
};
} // namespace grms
