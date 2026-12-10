// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// A hand pan part's hits: choices, not measurements. From GRM Hand Pan v0.2.3 (constants/sequencer.hpp there), except
// the finger a muted note or a harmonic lays: it stays for a length drawn on the hit, and presses as hard as its press
// says (Anthony, 10/12/2026; v0.2.3 laid it at the lightest force until the field was touched again).
#pragma once

namespace grms::handpan
{
// ---- a hit's circle (0..1): the bigger, the louder
inline constexpr double HIT_SIZE_DEFAULT = 0.5;
// its radius inside its field, from the smallest circle to the biggest (of the field's radius)
inline constexpr double HIT_RADIUS_MIN = 0.22;
inline constexpr double HIT_RADIUS_MAX = 0.8;

// ---- the finger a muted note or a harmonic lays: for so many steps, pressing so hard (0..1, from 2 to 20 N in equal
// ratios, modules/exciters/finger/resting_finger.hpp; above 0 for a muted note)
inline constexpr int HIT_LENGTH_DEFAULT = 1;
inline constexpr double HIT_PRESS_DEFAULT = 0.5;
} // namespace grms::handpan
