// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// How a scene is timed (scene/cost_probe.hpp): some sound untimed, then blocks timed one after the other for a while,
// or each at its time as a sound card asks (kit/cost_meter.hpp).
#pragma once

#include <cstddef>

namespace grms
{
struct CostTiming
{
    double warmup_seconds = 0.0; // of sound, untimed: the paths faded in, the tail filled
    double seconds = 0.0;        // timed for at least this long (not paced)
    std::size_t min_runs = 1;    // blocks timed at least (paced: exactly)
    bool paced = false;          // each block started at its time
};
} // namespace grms
