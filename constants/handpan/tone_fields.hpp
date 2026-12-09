// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// The tone fields of a handpan: their modes, how each radiates, the plate they are, how long they ring. Each value
// with its source and its spread (the spread is the sigma of the measurement in the networks: do not tighten it to get
// a number). Sources:
//   [RS07]  F. Rohner, S. Schaerer, "History, development and tuning of the HANG", Proc. ISMA 2007, Barcelona.
//   [MR07]  A. Morrison, T. D. Rossing, "Modes of vibration and sound radiation from the Hang",
//           Archives of Acoustics 32(3), 551-560 (2007).
//   [WMR08] D. Wessel, A. Morrison, T. D. Rossing, "Sound of the HANG", Proc. Mtgs. Acoust. 4, 035002 (2008),
//           doi:10.1121/1.3068630.
//   [A15]   E. Alon, "Analysis and synthesis of the handpan sound", MSc by research, University of York (2015),
//           anechoic recordings of four handpans from three makers, struck at the 'D' sweet spot.
//   [L69]   A. W. Leissa, "Vibration of plates", NASA SP-160 (1969), circular plates.
#pragma once

#include <array>

#include "models/handpan/decay_measurement.hpp"
#include "models/handpan/decay_statistics.hpp"
#include "models/handpan/field_mode_shape.hpp"
#include "models/handpan/measured_tone_field.hpp"

namespace grms::handpan
{
// ---- the tone fields: three tuned modes in the ratios 1:2:3 ([MR07] 3, [WMR08] 4, [A15] 4.2.1). The spread is
// the one of the measurements below (checked by test_constants_handpan)
inline constexpr double OCTAVE_RATIO = 2.0;
inline constexpr double COMPOUND_FIFTH_RATIO = 3.0;
inline constexpr double MODE_RATIO_SPREAD = 0.03;

inline constexpr std::array<MeasuredToneField, 5> MEASURED_TONE_FIELDS{{
    {"G3 central, high-voice Hang [MR07]", 189.0, 390.0, 593.0},
    {"F3 central, low-voice Hang [MR07]", 174.0, 348.0, 520.0},
    {"F#4, low-voice Hang [MR07]", 368.0, 738.0, 1104.0},
    {"D3 central, Integral Hang [WMR08]", 148.0, 295.0, 445.0},
    {"D3 damped, handpan 3 [A15]", 152.2, 298.1, 449.2},
}};

// the modes above the three tuned ones are not tuned: (2,1)a and (2,1)b of the G3 field at 1418 and 1543 Hz [MR07],
// a fourth resonance of the Integral Hang D3 at 1344 Hz [WMR08]: "the higher modes came to lie around the third
// octave due to the stiffening effect of the dome" [RS07]
inline constexpr std::array<double, 3> UNTUNED_MODE_RATIOS{1418.0 / 189.0, 1543.0 / 189.0, 1344.0 / 148.0};
// their spread covers the Integral Hang's 9.08 from the G3's 8.16
inline constexpr double UNTUNED_RATIO_SPREAD = 0.10;

// ---- the modes of a field, and how each radiates [MR07, section 4]: "The active intensity maps show monopole
// radiation characteristics at the fundamental and second harmonic frequencies ... The intensity field at the third
// resonance frequency exhibits a dipole pattern". The (2,1) modes have two nodal diameters [MR07]: quadrupoles.
inline constexpr std::array<FieldModeShape, 5> FIELD_MODE_SHAPES{{
    {"(0,1) fundamental", 1.0, 0.0, 0},
    {"(1,1)a octave", OCTAVE_RATIO, MODE_RATIO_SPREAD, 0},
    {"(1,1)b compound fifth", COMPOUND_FIFTH_RATIO, MODE_RATIO_SPREAD, 1},
    {"(2,1)a", UNTUNED_MODE_RATIOS[0], UNTUNED_RATIO_SPREAD, 2},
    {"(2,1)b", UNTUNED_MODE_RATIOS[1], UNTUNED_RATIO_SPREAD, 2},
}};

// the peaks of [A15] at four times a field's fundamental (the double octave, 0.6-1.3 kHz), with their T60 (Tables
// 6.2-6.4, 6.6 and 6.7-6.8, 6.10, 6.12): measured decays above the tuned modes of their field
inline constexpr std::array<DecayMeasurement, 6> HIGH_PEAK_DECAYS{{
    {1178.0, 4, 2.3}, // instrument 1, D4
    {787.2, 4, 5.0},  // instrument 2, G3
    {1049.0, 4, 1.8}, // instrument 2, C4
    {1253.0, 4, 1.7}, // instrument 2, Eb4
    {588.6, 4, 2.6},  // instrument 3, D3
    {1323.0, 4, 1.7}, // instrument 4, E4
}};

// ---- the tone field as a plate: f1 = lambda^2 / (2 pi a^2) * sqrt(D / (rho h)), D = E h^3 / (12 (1 - nu^2)).
// The edge of a field is "soft" [RS07], neither clamped nor simply supported: the frequency parameter lambda^2 is the
// geometric mean of the two circular plate values [L69], its spread half their ratio in dex, so that the effective
// radius carries this uncertainty.
inline constexpr double PLATE_LAMBDA2_CLAMPED = 10.2158;        // [L69] clamped circular plate, fundamental
inline constexpr double PLATE_LAMBDA2_SIMPLY_SUPPORTED = 4.935; // [L69] simply supported, nu = 0.3

// ---- the losses of the tuned modes: the loss law is solved from DECAY_MEASUREMENTS. Each measured T60 weighs
// with the spread of one tone field around the mean of all instruments, [A15] Table 4.2 (1.0 s over 2.9 s)
inline constexpr double LOSS_REFERENCE_FREQUENCY = 440.0; // Hz

// ---- the decay of the three strongest modes, undamped, [A15] Table 4.2
inline constexpr DecayStatistics DECAY_ALL{"all instruments", 2.9, 1.0, 0.9, 5.9};
inline constexpr std::array<DecayStatistics, 3> DECAY_BY_REGISTER{{
    {"low (B2-B3)", 3.2, 0.9, 1.6, 5.1},
    {"mid (C4-E4)", 3.0, 1.2, 1.2, 5.9},
    {"high (F4-C5)", 2.5, 0.9, 0.9, 4.2},
}};
} // namespace grms::handpan
