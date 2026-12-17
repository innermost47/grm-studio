// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// A didgeridoo player's lips and breath as solved from what was measured of them playing
// (instruments/didgeridoo/lip_calibration_solver.hpp): the lips' natural frequency relative to the bore's first free
// mode (the player tunes them to each instrument), their quality, the opening at rest, the area a pressure drives on
// the bore they were solved on (instruments/didgeridoo/didgeridoo_loop.hpp carries it to another bore), and the
// pressure in the lungs behind the tract.
#pragma once

namespace grms::didgeridoo
{
struct LipCalibration
{
    double tuning;        // natural frequency over the bore's first free mode
    double quality;       // w0 m / gamma
    double rest_area;     // m2 (negative: pressed together at rest)
    double gain;          // m2/(Pa s2), on a bore whose first free mode is `resonance`
    double lung_pressure; // Pa
    double resonance;     // Hz, the first free mode of the bore they were solved on
};
} // namespace grms::didgeridoo
