// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// A didgeridoo player's lips and breath as solved from what was measured of them playing
// (instruments/didgeridoo/lip_calibration_solver.hpp): the lips' natural frequency relative to the bore's first free
// mode (the player tunes them to each instrument), their quality, the opening at rest, the area a pressure drives,
// and the pressure in the lungs behind the tract.
#pragma once

namespace grms::didgeridoo
{
struct LipCalibration
{
    double tuning;        // natural frequency over the bore's first free mode
    double quality;       // w0 m / gamma
    double rest_area;     // m2 (negative: pressed together at rest)
    double gain;          // m2/(Pa s2)
    double lung_pressure; // Pa
};
} // namespace grms::didgeridoo
