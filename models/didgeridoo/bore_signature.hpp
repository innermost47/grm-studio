// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// What [S07] measured of each of its 38 instruments' input impedance, from 50 Hz to 3 kHz: the first resonance and
// its peak, the characteristic impedance, the peak's sharpness, where the second resonance stands, how fast the peaks
// fall, how harmonic they are, and the largest impedance between 1 and 2 kHz, the one players judge by.
#pragma once

namespace grms::didgeridoo
{
struct BoreSignature
{
    double first_resonance = 0.0;  // Hz, f1
    double first_peak = 0.0;       // Pa s/m3, Z1
    double characteristic = 0.0;   // Pa s/m3, Z0: the geometric mean of Z1 and the minimum after it
    double first_quality = 0.0;    // Q1
    double second_to_first = 0.0;  // f2 / f1
    double peak_decay = 0.0;       // s, lambda of Z_i = Z1 exp(-lambda (f_i - f1)) [S07] Eq. (1)
    double harmonicity = 0.0;      // slope of f_n against (2n - 1) f1
    double high_impedance = 0.0;   // Pa s/m3, the largest between 1 and 2 kHz
};
} // namespace grms::didgeridoo
