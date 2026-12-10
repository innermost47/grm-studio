// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// The parts every instrument plays: their grid and the way a drawn hit becomes a gesture. Choices of GRM Hand Pan
// v0.2.3 (constants/sequencer.hpp there), for Anthony's ear to tune, not measurements.
#pragma once

#include "constants/midi.hpp"

namespace grms::parts
{
// ---- the grid: beats are quarter notes, as a host counts them (ppq)
inline constexpr int TIME_SIGNATURE_NUMERATOR_DEFAULT = 4;
inline constexpr int TIME_SIGNATURE_DENOMINATOR_DEFAULT = 4;
inline constexpr int STEPS_PER_BEAT_DEFAULT = 4; // sixteenths in 4/4
inline constexpr double QUARTER_NOTE = 4.0;      // a whole note in quarter notes: a beat of the signature is 4 / denominator

// ---- a hit's circle (0..1) is a MIDI velocity, from the lightest to the hardest
inline constexpr int HIT_VELOCITY_MIN = 1;
inline constexpr int HIT_VELOCITY_MAX = midi::VELOCITIES - 1;

// ---- a flam: the second finger lands this long after the first (each grace this much earlier than the next)
inline constexpr double FLAM_GAP = 0.03; // s
} // namespace grms::parts
