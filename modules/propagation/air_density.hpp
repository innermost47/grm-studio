// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// The density of dry air, an ideal gas: rho = P M / (R T) (constants/air.hpp).
#pragma once

#include "constants/air.hpp"
#include "models/air_conditions.hpp"

namespace grms
{
class AirDensity
{
public:
    // kg/m3 at `pressure` (Pa) and `temperature` (K)
    static double of(double pressure, double temperature)
    {
        return pressure * air::MOLAR_MASS / (air::MOLAR_GAS_CONSTANT * temperature);
    }

    static double of(const AirConditions& conditions) { return of(conditions.pressure, conditions.temperature); }
};
} // namespace grms
