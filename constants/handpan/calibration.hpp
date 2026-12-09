// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// How the hand pan's calibrations listen to it: the measure its rendered notes share with the recordings
// (constants/handpan/recordings.hpp), and the strike its sympathy is solved on. Choices of the measure, not data.
#pragma once

#include "constants/handpan/scales.hpp"

namespace grms::handpan
{
// the sample rate the recordings are measured at, and the model rendered to compare
inline constexpr double CALIBRATION_SAMPLE_RATE = 44100.0; // Hz

// ---- the levels of a note's modes: a window 20 ms after the onset (past the contact), 0.5 s long
inline constexpr double LEVELS_SKIP = 0.02;  // s
inline constexpr double LEVELS_WINDOW = 0.5; // s
// the bands a mode is searched in, around its nominal frequency: the fundamental within 4 %, the octave and the fifth
// within 3 %, the untuned modes 6.5 to 9.5 times the fundamental
inline constexpr double FUNDAMENTAL_LOW = 0.96;
inline constexpr double FUNDAMENTAL_HIGH = 1.04;
inline constexpr double TUNED_BAND = 0.03;
inline constexpr double UNTUNED_CENTRE = 8.0;
inline constexpr double UNTUNED_BAND = 0.1875;
inline constexpr double UNTUNED_LOW = 6.5;
inline constexpr double UNTUNED_HIGH = 9.5;
// the attack: what sounds above ten times the fundamental, from 2 ms before to 12 ms after the onset
inline constexpr double ATTACK_CUTOFF_RATIO = 10.0;
inline constexpr double ATTACK_BEFORE = 0.002; // s
inline constexpr double ATTACK_AFTER = 0.012;  // s

// ---- the sympathy: a D4 strike on a D Kurd (the field [A15] measured), its energy summed over this long
inline constexpr int SYMPATHY_PROBE_NOTE = D_KURD[4];
inline constexpr double SYMPATHY_LISTEN = 3.0; // s
} // namespace grms::handpan
