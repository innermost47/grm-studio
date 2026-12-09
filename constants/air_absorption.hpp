// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// How much the air takes from a pure tone along its way: a classical and rotational part, and the vibrational
// relaxation of oxygen and nitrogen, whose frequencies the water vapour sets. Source:
//   [BASS95]  H. E. Bass, L. C. Sutherland, A. J. Zuckerwar, D. T. Blackstock, D. M. Hester, "Atmospheric absorption
//             of sound: Further developments", J. Acoust. Soc. Am. 97(1), 680-683 (1995), doi:10.1121/1.412989,
//             Eqs. (2)-(6): the expressions of ISO 9613-1:1993, as the paper states. Valid from 50 Hz to 10 kHz.
// Eq. (3) prints 0.01278 for the oxygen term; ISO 9613-1 has 0.01275, and only 0.01275 gives the paper's own worked
// example (1.078 dB/100 m at 1 kHz, 20 degrees C, 10 %, 0.5 atm): 0.01278 gives 1.080. The erratum of the paper
// (J. Acoust. Soc. Am. 99, 1259 (1996)) was not read.
#pragma once

namespace grms::air_absorption
{
inline constexpr double REFERENCE_TEMPERATURE = 293.15; // K, T0
inline constexpr double TRIPLE_POINT = 273.16;          // K, T01

// Eq. (2): log10(psat / ps0) = A (T01 / T)^B + C
inline constexpr double SATURATION_A = -6.8346;
inline constexpr double SATURATION_B = 1.261;
inline constexpr double SATURATION_C = 4.6151;

// Eq. (4): Fr,O = (24 + 4.04e4 h (0.02 + h) / (0.391 + h)) / ps0, Hz/atm
inline constexpr double OXYGEN_DRY = 24.0;
inline constexpr double OXYGEN_HUMID = 4.04e4;
inline constexpr double OXYGEN_NUMERATOR = 0.02;
inline constexpr double OXYGEN_DENOMINATOR = 0.391;

// Eq. (5): Fr,N = (T0 / T)^(1/2) (9 + 280 h exp(-4.17 ((T0 / T)^(1/3) - 1))) / ps0, Hz/atm
inline constexpr double NITROGEN_DRY = 9.0;
inline constexpr double NITROGEN_HUMID = 280.0;
inline constexpr double NITROGEN_EXPONENT = -4.17;

// Eq. (3), nepers / (m atm)
inline constexpr double CLASSICAL = 1.84e-11;
inline constexpr double OXYGEN_STRENGTH = 0.01275; // ISO 9613-1 (see above)
inline constexpr double OXYGEN_TEMPERATURE = 2239.1; // K
inline constexpr double NITROGEN_STRENGTH = 0.1068;
inline constexpr double NITROGEN_TEMPERATURE = 3352.0; // K

// the humidity of a room nobody set: 50 %, a setting, not a measurement
inline constexpr double ROOM_RELATIVE_HUMIDITY = 50.0; // %
} // namespace grms::air_absorption
