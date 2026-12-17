// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// What a didgeridoo player knows of the instrument in front of them, to play a part on it
// (instruments/didgeridoo/part_performance.hpp): how hard they blow, the drone they hear, the tension that sends the
// lips onto the bore's second resonance.
#pragma once

namespace grms::didgeridoo
{
struct PlayerTuning
{
    double lungs = 0.0;        // Pa, the pressure of a breath of 1
    double drone = 0.0;        // Hz, what the sung pitch counts from
    double toot_tension = 1.0; // the lips' tension of a toot
};
} // namespace grms::didgeridoo
