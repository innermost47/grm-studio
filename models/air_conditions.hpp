// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// The air a room holds: what sets how fast sound travels in it and how much of it the air takes along the way.
#pragma once

#include "constants/air.hpp"
#include "constants/air_absorption.hpp"

namespace grms
{
struct AirConditions
{
    double temperature = air::ROOM_TEMPERATURE;                          // K
    double relative_humidity = air_absorption::ROOM_RELATIVE_HUMIDITY; // %
    double pressure = air::STANDARD_PRESSURE;                           // Pa

    bool operator==(const AirConditions&) const = default;
};
} // namespace grms
