// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// What the audio thread spends on a scene on the machine the studio runs on, measured at start-up
// (scene/cost_probe.hpp): the cost model at one rate and one block, how much slower a bad block is than a typical one,
// and how well the threads share the sources.
#pragma once

#include <cstddef>

#include "models/cost_model.hpp"

namespace grms
{
struct MachineCosts
{
    double sample_rate = 0.0;
    int block = 0;           // samples
    std::size_t threads = 1; // the audio thread and its helpers
    CostModel model;         // seconds per sample, typical blocks
    double margin = 1.0;     // the 99th percentile of a block over its median
    double efficiency = 1.0; // the threads' work over what T threads would do if each were the only one working

    bool operator==(const MachineCosts&) const = default;
};
} // namespace grms
