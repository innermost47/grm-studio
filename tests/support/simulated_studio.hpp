// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// The studio as it first opens (app/studio_application.hpp) on a simulated machine (support/simulated_machine.hpp):
// what the interface's tests play, the same however busy the machine running them is (measured, a busy machine may
// not hear a second hand pan, and what the test does next with it fails).
#pragma once

#include "app/studio_application.hpp"
#include "models/studio_setup.hpp"
#include "support/simulated_machine.hpp"

namespace grms::test
{
inline StudioSetup simulated_studio(double sample_rate, int block)
{
    StudioSetup setup = ui::StudioApplication::first_setup();
    setup.costs = simulated_machine(sample_rate, block, setup.threads, 1.0);
    return setup;
}
} // namespace grms::test
