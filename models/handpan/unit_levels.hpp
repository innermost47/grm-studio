// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once

#include "models/handpan/mode_levels.hpp"

namespace grms::handpan
{
// what the model gives a recorded note with every participation at 1, and its attack without the click
struct UnitLevels
{
    ModeLevels levels;
    double attack_without_click = 0.0; // dB
};
} // namespace grms::handpan
