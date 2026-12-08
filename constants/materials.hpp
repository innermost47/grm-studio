// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// The materials the instruments are made of, each value with its source and its spread. Sources:
//   [EC3]  EN 1993-1-1 (Eurocode 3) 3.2.6, design values of structural steel; EN 1991-1-1 Table A.4, unit weight.
#pragma once

#include "models/measured.hpp"

namespace grms::materials
{
// ---- structural steel. A maker rarely publishes its sheet's figures (PANArt: a "high Young's modulus", no value):
// the spread covers what the standards and the software in use give.
inline constexpr Measured STEEL_YOUNG_MODULUS{210.0e9, 0.025}; // Pa, [EC3] 210 GPa; 205 GPa elsewhere in practice
inline constexpr Measured STEEL_POISSON_RATIO{0.30, 0.03};     // [EC3]
inline constexpr Measured STEEL_DENSITY{7925.0, 0.01};         // kg/m3, [EC3] 77.0-78.5 kN/m3 = 7850-8000 kg/m3

// what [EC3] publishes, for the test that the spreads above cover it
inline constexpr double STEEL_YOUNG_MODULUS_LOW = 205.0e9; // Pa
inline constexpr double STEEL_YOUNG_MODULUS_HIGH = 210.0e9; // Pa
inline constexpr double STEEL_DENSITY_LOW = 7850.0;  // kg/m3
inline constexpr double STEEL_DENSITY_HIGH = 8000.0; // kg/m3
} // namespace grms::materials
