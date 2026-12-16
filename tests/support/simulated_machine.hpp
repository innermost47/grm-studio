// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// A machine's costs simulated (models/machine_costs.hpp), the same on every machine and however busy it is: what the
// tests that must not depend on the probe's measure give a session or a time budget.
#pragma once

#include <cstddef>

#include "models/machine_costs.hpp"

namespace grms::test
{
// a tail of 1 us a sample, a path of 30 ns, a source of 5 ns; bad blocks 1.5 times typical ones
inline MachineCosts simulated_machine(double sample_rate, int block, std::size_t threads, double efficiency)
{
    MachineCosts costs;
    costs.sample_rate = sample_rate;
    costs.block = block;
    costs.threads = threads;
    costs.model.tail = {1e-6, 0.01};
    costs.model.source = {5e-9, 0.05};
    costs.model.path = {3e-8, 0.01};
    costs.margin = 1.5;
    costs.efficiency = efficiency;
    return costs;
}
} // namespace grms::test
