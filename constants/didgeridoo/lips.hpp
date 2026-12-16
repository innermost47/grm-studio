// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// The player's lips on a didgeridoo, a valve that swings outward (+, -): what was measured of their motion, and the
// lip equation's values that are given (docs/didgeridoo.md). No source gives their mass, stiffness or damping: they
// are solved from these measurements (lot 16b). Sources:
//   [T06]  A. Z. Tarnopolsky et al., "Vocal tract resonances and the sound of the Australian didjeridu (yidaki) I.
//          Experiment", J. Acoust. Soc. Am. 119, 1194-1204 (2006).
//   [F06]  N. H. Fletcher et al., "... II. Theory", J. Acoust. Soc. Am. 119, 1205-1213 (2006).
//   [S07]  J. Smith et al., "... III. Determinants of playing quality", J. Acoust. Soc. Am. 121, 547-558 (2007).
#pragma once

#include "models/measured_range.hpp"

namespace grms::didgeridoo
{
// m z'' + gamma z' + m w0^2 (z - z0) = A (sigma1 p_M + sigma2 p_D): the outward swinging door is (+1, -1) [F06]
// Eq. (9), observed on didjeridu players [T06] [F06]
inline constexpr double MOUTH_PRESSURE_SIGN = 1.0;
inline constexpr double BORE_PRESSURE_SIGN = -1.0;

// the drone sits a little above the bore's first resonance: 1.03 f1 in [F06] Table I, "about 3 Hz above" measured
// [T06], 2 % on average on 38 instruments [S07]; a player moves it over about a semitone, 6 % [F06]
inline constexpr double PLAYING_ABOVE_RESONANCE = 1.03;
inline constexpr double PLAYING_RANGE = 0.06;
inline constexpr double NOMINAL_ABOVE_RESONANCE = 1.02;

// the lips closed about half the cycle [T06] Fig. 9(b), [F06] (zeta about pi / 2)
inline constexpr double OPEN_FRACTION = 0.5;
// the open area at its peak: about 135 mm2 tongue high, 110 mm2 tongue low [T06] Fig. 9(b)
inline constexpr MeasuredRange PEAK_OPEN_AREAS{110.0e-6, 135.0e-6}; // m2
// the open area's harmonics fall as s_n = s0 / n^2 [F06] Eq. (8), [T06] Fig. 9(c)
inline constexpr double AREA_HARMONIC_EXPONENT = 2.0;
// the steady open area of [F06] Table I (a model value)
inline constexpr double MODEL_STEADY_AREA = 50.0e-6; // m2
} // namespace grms::didgeridoo
