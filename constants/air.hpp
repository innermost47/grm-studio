// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// The air every instrument and the room sound in: c^2 = gamma R T / M, rho = p M / (R T). Sources:
//   [CODATA]  CODATA 2018 recommended values: the molar gas constant, exact since the SI of 2019.
//   [CIPM07]  A. Picard, R. S. Davis, M. Glaeser, K. Fujii, "Revised formula for the density of moist air
//             (CIPM-2007)", Metrologia 45(2), 149-155 (2008), doi:10.1088/0026-1394/45/2/004.
//   [KF00]    L. E. Kinsler, A. R. Frey et al., "Fundamentals of Acoustics", 4th ed. (2000), appendix A10.
//   [CGPM54]  10th CGPM (1954), Resolution 4: the standard atmosphere, 101 325 Pa.
#pragma once

namespace grms::air
{
// the ratio of the specific heats of a diatomic ideal gas, 7/5; [KF00] gives 1.402 for air at 20 degrees C
inline constexpr double HEAT_CAPACITY_RATIO = 1.4;

inline constexpr double MOLAR_GAS_CONSTANT = 8.314462618; // J/(mol K) [CODATA]

// dry air with 400 ppm of CO2: [CIPM07] 28.96546 g/mol, here to five digits
inline constexpr double MOLAR_MASS = 0.028965; // kg/mol

inline constexpr double STANDARD_PRESSURE = 101325.0; // Pa [CGPM54]

// the temperature of a room nobody set: 20 degrees C, a setting, not a measurement
inline constexpr double ROOM_TEMPERATURE = 293.15; // K
} // namespace grms::air
