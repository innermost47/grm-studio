// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once

#include "constants/handpan/parts.hpp"
#include "models/hand.hpp"
#include "models/handpan/hit_kind.hpp"

namespace grms::handpan
{
// one hit drawn on a field at a step (GRM Hand Pan); two on one field at one step are a flam
struct PatternHit
{
    int step = 0;  // from the start of the pattern
    int field = 0; // index in the instrument's notes, the ding first (a change of scale keeps the hits on their fields)
    double x = 0.0, y = 0.0; // where on the field, in the room its circle has (-1..1): x along its long axis, y along
                             // its short one (instruments/handpan/hit_place.hpp)
    double size = HIT_SIZE_DEFAULT;          // 0..1, the circle drawn: the bigger, the louder
    HandChoice hand = HandChoice::automatic; // the hand forced, or the player's choice when played
    HitKind kind = HitKind::strike;
    int length = HIT_LENGTH_DEFAULT;  // steps a muted note's or a harmonic's finger stays laid
    double press = HIT_PRESS_DEFAULT; // 0..1, how hard it presses

    bool operator==(const PatternHit&) const = default;
};
} // namespace grms::handpan
