// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// The air column of a wind instrument, a chain of cylinders and truncated cones: the losses at its walls and how its
// open end radiates, as the model of [F06] gives them (in SI units). Sources:
//   [F06]  N. H. Fletcher, L. C. L. Hollenberg, J. Smith, A. Z. Tarnopolsky, J. Wolfe, "Vocal tract resonances and
//          the sound of the Australian didjeridu (yidaki) II. Theory", J. Acoust. Soc. Am. 119, 1205-1213 (2006).
#pragma once

#include "models/grid_step.hpp"

namespace grms::air_columns
{
// the wall losses, k = w / c - j alpha, alpha = 1e-5 beta sqrt(w) / d [F06] Eq. (4)
inline constexpr double WALL_LOSS_SCALE = 1.0e-5;
// beta "is about 2.4 for perfectly smooth walls" [F06]
inline constexpr double SMOOTH_WALL_LOSS = 2.4;

// the radiation impedance of an open end of diameter d2: Z_R = 7e-4 w^2 + 0.5 j w / d2 when k d2 << 1, and rho c / A2
// = 500 / d2^2 when k d2 >> 1 [F06] Eq. (6)
inline constexpr double RADIATION_RESISTANCE = 7.0e-4; // Pa s^3/m3
inline constexpr double RADIATION_INERTANCE = 0.5;     // Pa s/m2
inline constexpr double RADIATION_HIGH = 500.0;        // Pa s/m

// the longest piece of a cone whose losses are taken at one diameter (its mean): a numerical step, not data;
// test_bore_impedance shows the impedance no longer moves when it is halved
inline constexpr double LOSS_PIECE = 0.02; // m

// the grid an air column's resonances are searched on: a quarter of the narrowest peak's width, f / 4Q, at every
// frequency, Q the sharpest measured on a didjeridu (86 at 50 Hz [S07]; its higher peaks are broader). A numerical step
inline constexpr double SHARPEST_QUALITY = 86.0;
inline constexpr GridStep PEAK_SEARCH{0.0, 1.0 / (4.0 * SHARPEST_QUALITY)};

// the open end's correction of a truncated cone, L' = L + 0.3 d2 [F06] Eq. (1)
inline constexpr double END_CORRECTION = 0.3;
} // namespace grms::air_columns
