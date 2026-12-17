// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// The bore a composer chooses for a didgeridoo: how long it is, how wide at the mouth and at the open end, and where
// it starts to flare. The bore runs as a cylinder of the mouth's diameter, then as a cone out to the open end: a PVC
// pipe when it never flares, a truncated cone when it flares from the mouth, the overall shape of a traditional
// instrument, "a heavily truncated cone" [W24], in between. Its default is the bore the player's lips are calibrated
// on (constants/didgeridoo/bore.hpp).
#pragma once

namespace grms::didgeridoo
{
struct BoreDesign
{
    double length = 1.5;           // m
    double mouth_diameter = 0.040; // m
    double end_diameter = 0.090;   // m
    double flare_start = 2.0 / 3.0; // of the length, run as a cylinder before the cone

    bool operator==(const BoreDesign&) const = default;
};
} // namespace grms::didgeridoo
