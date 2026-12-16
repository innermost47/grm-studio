// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// The parts every instrument plays: their grid and the way a drawn hit becomes a gesture. Choices of GRM Hand Pan
// v0.2.3 (constants/sequencer.hpp there), for Anthony's ear to tune, not measurements.
#pragma once

#include <cstddef>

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

// ---- the signatures offered: numerator, denominator, steps in a beat (sixteenths; v0.2.3's SIGNATURES)
inline constexpr int SIGNATURES[][3] = {{4, 4, 4}, {3, 4, 4}, {2, 4, 4}, {5, 4, 4},
                                        {6, 8, 2}, {7, 8, 2}, {9, 8, 2}, {12, 8, 2}};

// ---- a section of the conductor: the most bars it lasts, the most times it plays (v0.2.3's BAR_CHOICES and
// BLOCK_COUNT_MAX)
inline constexpr int SECTION_BARS_MAX = 16;
inline constexpr int SECTION_REPEATS_MAX = 16;
// its variants (Anthony, 16/12/2026: a fill at the end...): A to D
inline constexpr int SECTION_VARIANTS_MAX = 4;

// ---- a flam: the second finger lands this long after the first (each grace this much earlier than the next)
inline constexpr double FLAM_GAP = 0.03; // s

// ---- a part rehearsed by its player (instruments/handpan/part_rehearsal.hpp), to tell the roll which hand plays each
// hit: the loop played this many times, the last one told (the first starts with both hands free, as a loop never does)
inline constexpr int REHEARSAL_PASSES = 2;

// ---- the changes to what is composed that can be undone (session/composition_history.hpp), the oldest forgotten
inline constexpr std::size_t EDIT_HISTORY_LIMIT = 200;
} // namespace grms::parts
