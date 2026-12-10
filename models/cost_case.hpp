// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// A scene measured on the audio thread (scene/cost_network.hpp): how many sources, how many paths each, the block, and
// what a block cost (kit/cost_meter.hpp).
#pragma once

#include <cstddef>

#include "models/cost_stats.hpp"

namespace grms
{
struct CostCase
{
    std::size_t sources = 0; // 0: the room's tail alone
    std::size_t paths = 0;   // per source
    int block = 0;           // samples
    CostStats cost;          // seconds per block
};
} // namespace grms
