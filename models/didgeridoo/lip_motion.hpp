// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// What the lips did while a drone held steady, as [T06] measured it on players: how fast, how long open, how wide,
// how much air, how fast the harmonics of their opening fall (s_n against n, in a log-log slope: -2 measured), and the
// pressure in the mouth behind them.
#pragma once

namespace grms::didgeridoo
{
struct LipMotion
{
    double frequency = 0.0;      // Hz
    double open_fraction = 0.0;  // of each cycle
    double peak_area = 0.0;      // m2
    double mean_flow = 0.0;      // m3/s
    double harmonic_slope = 0.0; // d ln s_n / d ln n, n = 1 to 5
    double mouth_pressure = 0.0; // Pa, mean
};
} // namespace grms::didgeridoo
