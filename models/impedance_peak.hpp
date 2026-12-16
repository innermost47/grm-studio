// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// A maximum of an input impedance: where it stands, how high, how sharp (its frequency over the width between the
// two points where the magnitude has fallen by sqrt 2).
#pragma once

namespace grms
{
struct ImpedancePeak
{
    double frequency; // Hz
    double magnitude; // Pa s/m3
    double quality;
};
} // namespace grms
