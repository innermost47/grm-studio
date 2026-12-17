// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// The didgeridoo player's lips and breath as the build solved them (tools/solve_didgeridoo_lips.cpp): pressed together
// at rest, opened by the pressure, tuned below the bore's first resonance.
#pragma once

#include "models/didgeridoo/lip_calibration.hpp"
#include "solved_didgeridoo_lips.hpp"

namespace grms::didgeridoo
{
inline constexpr LipCalibration SOLVED_LIPS{solved::TUNING, solved::QUALITY, solved::REST_AREA, solved::GAIN,
                                            solved::LUNG_PRESSURE, solved::RESONANCE};
} // namespace grms::didgeridoo
