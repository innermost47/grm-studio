// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// How fast sound travels in air: c^2 = gamma R T / M (constants/air.hpp), the relation the Helmholtz network solves.
#pragma once

#include <cmath>

#include "constants/air.hpp"
#include "models/air_conditions.hpp"

namespace grms
{
class SoundSpeed
{
public:
    // m/s
    static double of(const AirConditions& conditions)
    {
        return std::sqrt(air::HEAT_CAPACITY_RATIO * air::MOLAR_GAS_CONSTANT * conditions.temperature / air::MOLAR_MASS);
    }
};
} // namespace grms
