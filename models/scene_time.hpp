// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// The audio thread's time the scene may take (scene/time_budget.hpp): what the machine spends, measured at start-up
// (scene/cost_probe.hpp), and the share of each block left to the scene, a studio setting (Anthony, 10/12/2026): the
// rest goes to the instruments and everything else the block holds.
#pragma once

#include "models/machine_costs.hpp"

namespace grms
{
struct SceneTime
{
    MachineCosts costs;
    double share = 0.0; // of each block's real time, in (0, 1]

    bool operator==(const SceneTime&) const = default;
};
} // namespace grms
