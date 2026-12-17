// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// The bore of a didgeridoo: what real instruments measure, and the values of the model that computes its impedance
// (docs/didgeridoo.md). Each value with its source; a value a source uses in its model without measuring it is said
// to be a model value. Sources:
//   [T06]  A. Z. Tarnopolsky, N. H. Fletcher, L. C. L. Hollenberg, B. D. Lange, J. Smith, J. Wolfe, "Vocal tract
//          resonances and the sound of the Australian didjeridu (yidaki) I. Experiment", J. Acoust. Soc. Am. 119,
//          1194-1204 (2006).
//   [F06]  N. H. Fletcher, L. C. L. Hollenberg, J. Smith, A. Z. Tarnopolsky, J. Wolfe, "... II. Theory",
//          J. Acoust. Soc. Am. 119, 1205-1213 (2006).
//   [S07]  J. Smith, G. Rey, P. Dickens, N. Fletcher, L. Hollenberg, J. Wolfe, "... III. Determinants of playing
//          quality", J. Acoust. Soc. Am. 121, 547-558 (2007), doi:10.1121/1.2384849. 38 traditional instruments.
//   [SP08] M. Schneider, J. Smith, J. Wolfe, "Improving the quality of a simple plastic 'didjeridu'", Proc.
//          Acoustics 2008, Geelong.
//   [W24]  J. Wolfe, J. Smith, "A review of didjeridu (didgeridoo) acoustics", Proc. Mtgs. Acoust. 52, 035004
//          (2024), doi:10.1121/2.0001868.
#pragma once

#include <array>
#include <cstddef>

#include "models/bore_segment.hpp"
#include "models/measured.hpp"
#include "models/measured_range.hpp"

namespace grms::didgeridoo
{
// ---- real instruments
inline constexpr Measured LENGTH{1.35, 0.11};                 // m, [T06] [W24] 1.2-1.5 m
inline constexpr Measured MOUTH_DIAMETER{0.040, 0.25};        // m, [T06] 30-50 mm at the blowing end
inline constexpr MeasuredRange MOUTH_DIAMETERS{0.030, 0.060}; // m, [S07] Fig. 11(a), 38 instruments
inline constexpr MeasuredRange FAR_END_DIAMETERS{0.040, 0.150}; // m, [T06] 40-150 mm at the open end
// the overall flare d_out / d_in of the 38 instruments: from 1 to 3.9 (the best one), read on [S07] Fig. 11(c)
inline constexpr MeasuredRange FLARE_RATIOS{1.0, 3.9};
// the widest mouth end a player's face seals: "50 mm appears to be a practical upper limit" [SP08]
inline constexpr double WIDEST_SEALED_MOUTH = 0.050; // m
// the PVC pipes players were given to play: 25, 38 and 50 mm inside [S07] [SP08]
inline constexpr MeasuredRange PVC_DIAMETERS{0.025, 0.050}; // m

// the input impedance of the 38 instruments of [S07], measured from 50 Hz to 3 kHz
inline constexpr MeasuredRange FIRST_RESONANCES{50.0, 105.0};   // Hz, f1 [S07] III D 5
inline constexpr MeasuredRange CHARACTERISTIC_IMPEDANCES{0.2e6, 1.0e6}; // Pa s/m3, Z0 [S07] III D 1
inline constexpr MeasuredRange FIRST_PEAKS{5.0e6, 40.0e6};      // Pa s/m3, Z1 [S07] III D 2
inline constexpr MeasuredRange FIRST_PEAK_RATIOS{20.0, 70.0};   // Z1 / Z0 [S07] III D 3
inline constexpr MeasuredRange FIRST_QUALITY_FACTORS{12.0, 86.0}; // Q1 [S07] III D 4
inline constexpr MeasuredRange SECOND_TO_FIRST{2.6, 3.0};       // f2 / f1 [S07] III E 1
inline constexpr MeasuredRange HARMONICITIES{0.72, 1.0};        // slope of f_n against (2n - 1) f1 [S07] III E 2
// lambda of Z_i = Z1 exp(-lambda (f_i - f1)), "1 to 6 kHz-1", fitted to the first 3-6 maxima of log Z [S07] Eq. (1)
inline constexpr MeasuredRange PEAK_DECAYS{1.0e-3, 6.0e-3}; // s
// the largest impedance between 1 and 2 kHz: about 1 MPa s/m3 or less for the best instruments, 3 or more for the
// worst [S07] III F
inline constexpr double BEST_HIGH_IMPEDANCE = 1.0e6;  // Pa s/m3
inline constexpr double WORST_HIGH_IMPEDANCE = 3.0e6; // Pa s/m3
inline constexpr double QUALITY_BAND_LOW = 1000.0;    // Hz [S07]
inline constexpr double QUALITY_BAND_HIGH = 2000.0;   // Hz [S07]
// Z0 against d_in^-2: "190 +- 30 MPa s m^-5" on the 38 instruments, "around 500" for a cylinder [S07] III H. Its
// unit reads as Z0 in MPa s m^-3 against d in mm (a cylinder's 4 rho c / pi is 526 Pa s/m): the same numbers in SI
inline constexpr Measured CHARACTERISTIC_SLOPE{190.0, 30.0 / 190.0}; // Pa s/m
inline constexpr double CYLINDER_CHARACTERISTIC_SLOPE = 500.0;      // Pa s/m, [S07] "around"

// ---- the model of [F06], section II C (the rest of it in constants/air_columns.hpp)
// beta, the wall losses of a rough bore: "may become much larger" than a smooth one's 2.4 [F06]; 12 is the value of
// its Table I (a model value)
inline constexpr double ROUGH_WALL_LOSS = 12.0;
// a whole bore that rough sharpens its first peak less than any of the 38 instruments (Q1 about 11, Z1 / Z0 about
// 11); beta calibrated instead on [S07]: the calibration bore's Q1 at the geometric middle of theirs (12 to 86: 32),
// Z1 / Z0 kept within theirs (test_termite_bore)
inline constexpr double TERMITE_WALL_LOSS = 4.0;

// ---- a termite-eaten bore (instruments/didgeridoo/termite_bore.hpp): no profile was ever published, "unknown even to
// the experimenters" [S07]; the galleries a stick leaves are a choice, kept only where the impedance stays within the
// ranges of the 38 instruments
inline constexpr double GALLERY_SPACING = 0.10; // m, between two diameters drawn
inline constexpr double GALLERY_DEPTH = 0.2;    // each drawn diameter within +-20 % of the design's

// ---- numerical: the free modes the audio thread has room for, below three times the 3 kHz band (BoreModes); the
// longest bore a composer may choose (2.7 m, a cone flaring from 25 mm) has 140 of them: a third more
inline constexpr std::size_t MAX_BORE_MODES = 192;

// ---- PVC pipes, 1.2 m [SP08] Fig. 2, judged 2.0, 3.2, 4.0 / 10 for 26 (25), 38, 50 mm [SP08] [S07]
inline constexpr double PVC_LENGTH = 1.2; // m

// the bore the player's lips are calibrated on: a cylinder of the usual mouth diameter flaring into a cone, smooth,
// its first resonance (69.4 Hz) at the usual drone (a choice; its impedance within [S07]'s ranges,
// test_bore_impedance)
inline constexpr std::array<BoreSegment, 2> CALIBRATION_BORE{{{1.0, 0.040, 0.040}, {0.5, 0.040, 0.090}}};
} // namespace grms::didgeridoo
