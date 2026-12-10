// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// What a piece of work costs, measured over many runs (kit/cost_meter.hpp): seconds per run.
#pragma once

#include <cstddef>

namespace grms
{
struct CostStats
{
    double median = 0.0; // the typical run
    double p99 = 0.0;    // 99 runs in 100 are this fast or faster: what a real-time deadline must allow
    double mean = 0.0;
    std::size_t runs = 0;
};
} // namespace grms
