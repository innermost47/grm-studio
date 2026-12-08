// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once

#include "models/measured.hpp"

namespace grms
{
// what the Helmholtz network (modules/resonators/helmholtz_network.hpp) gives a vessel whose air mode is measured
struct HelmholtzCavity
{
    Measured frequency;        // Hz
    Measured t60;              // s, radiation losses only: an upper bound
    Measured quality_factor;   // radiation losses only
    Measured volume;           // m3
    Measured neck_conductance; // m, S / L': the opening over its effective length
    double speed_of_sound;     // m/s
};
} // namespace grms
