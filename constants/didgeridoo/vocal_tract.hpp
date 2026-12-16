// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// The player's vocal tract, measured just inside the lips while playing, and the network of [F06] that stands for it
// with the glottis and the lungs (docs/didgeridoo.md). Sources:
//   [T05]  A. Z. Tarnopolsky et al., "The vocal tract and the sound of a didgeridoo", Nature 436, 39 (2005),
//          doi:10.1038/436039a.
//   [T06]  A. Z. Tarnopolsky et al., "Vocal tract resonances and the sound of the Australian didjeridu (yidaki) I.
//          Experiment", J. Acoust. Soc. Am. 119, 1194-1204 (2006).
//   [F06]  N. H. Fletcher et al., "... II. Theory", J. Acoust. Soc. Am. 119, 1205-1213 (2006).
#pragma once

#include <array>

#include "models/measured.hpp"
#include "models/measured_range.hpp"

namespace grms::didgeridoo
{
// ---- measured while playing, from 0.2 to 3 kHz [T06]
// tongue high, near the palate: broad peaks at about 1.5, 2.1 and 2.8 kHz [T06]
inline constexpr std::array<double, 3> HIGH_TONGUE_PEAKS{1500.0, 2100.0, 2800.0}; // Hz
// a frequency given as "about" 1.5 kHz is taken to half its last digit: +- 50 Hz
inline constexpr double ABOUT_FREQUENCY = 50.0; // Hz
// the first of them, about 8 MPa s/m3 [T06] Fig. 4(d): to half its last digit
inline constexpr Measured HIGH_TONGUE_FIRST_PEAK{8.0e6, 0.5 / 8.0}; // Pa s/m3
// the tract's maxima "2 to 10 MPa s m-3" in 1-3 kHz [T06]
inline constexpr MeasuredRange TRACT_PEAKS{2.0e6, 10.0e6}; // Pa s/m3
// tongue low: no strong peak, about 1 MPa s/m3 [T06] Fig. 7
inline constexpr double LOW_TONGUE_LEVEL = 1.0e6; // Pa s/m3
// the formant of the high drone, between tract peaks at 1.5 and 2.0 kHz [T05] Fig. 1
inline constexpr double HIGH_DRONE_FORMANT = 1800.0; // Hz
// the sound's envelope minima against the tract's maxima: slope 0.93, r = 0.98, 46 measurements, 3 players [T05]
inline constexpr double FORMANT_SLOPE = 0.93;
inline constexpr double FORMANT_CORRELATION = 0.98;

// ---- the glottis and the lungs [F06] II A
// the lungs below the folds: almost purely resistive near 70 Hz and from 0.5 to 3 kHz, "about" the bronchus's
// characteristic impedance (a model value)
inline constexpr double LUNG_RESISTANCE = 2.0e6; // Pa s/m3
// adducted folds: an opening of about 2 x 10 mm, an effective thickness of "perhaps" 5 mm (model values)
inline constexpr double GLOTTAL_AREA = 20.0e-6;    // m2
inline constexpr double GLOTTAL_LENGTH = 5.0e-3;   // m
inline constexpr double TRACHEA_DIAMETER = 0.020;  // m, "about"

// ---- the simplified tract of [F06] Fig. 2(d), Table I (high tongue): two series LRC branches in parallel with the
// branch of the glottis and the lungs (model values). A series branch lets the most flow through at its resonance:
// "two resonant impedance minima above 1000 Hz, in this case at 1500 and 2500 Hz, being separated by an impedance
// maximum" [F06] V
inline constexpr std::array<double, 2> MODEL_TRACT_MINIMA{1500.0, 2500.0}; // Hz
inline constexpr double MODEL_TRACT_QUALITY = 10.0;
inline constexpr double MODEL_TRACT_IMPEDANCE = 4.0e6; // Pa s/m3, (L / C)^1/2
} // namespace grms::didgeridoo
