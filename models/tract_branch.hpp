// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// One series-resonant branch of a vocal tract's network [F06] Fig. 2(d): an inertance L, a resistance R and a
// compliance C in series, told by what they make: their resonance 1 / 2 pi sqrt(LC), its quality, (L / C)^1/2.
#pragma once

namespace grms
{
struct TractBranch
{
    double resonance; // Hz, where the branch lets the most flow through: a minimum of the tract's impedance
    double quality;
    double impedance; // Pa s/m3, (L / C)^1/2
};
} // namespace grms
