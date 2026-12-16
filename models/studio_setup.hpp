// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// What a session opens with (session/studio_session.hpp): the project (models/studio_project.hpp), and the machine it
// plays on: the sound card's rate and block, the threads the audio thread shares the room with and the share of each
// block the room may take (studio settings); what the machine costs, once measured.
#pragma once

#include <cstddef>
#include <optional>

#include "constants/session.hpp"
#include "models/machine_costs.hpp"
#include "models/studio_project.hpp"

namespace grms
{
struct StudioSetup
{
    StudioProject project;
    double sample_rate = 0.0;
    int block = 0;                // samples the sound card asks for at a time, at most
    std::size_t threads = 1;      // the audio thread and its helpers
    double scene_share = session::SCENE_SHARE_DEFAULT; // of each block, to the room
    std::size_t path_budget = session::PATH_BUDGET_DEFAULT; // the whole scene's, within the time given
    // the machine's costs at this rate, block and threads (scene/cost_probe.hpp), measured by a session before: not
    // measured again; measured when absent or made at another rate, block or threads
    std::optional<MachineCosts> costs = std::nullopt;

    bool operator==(const StudioSetup&) const = default;
};
} // namespace grms
