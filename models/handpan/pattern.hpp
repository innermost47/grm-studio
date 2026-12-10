// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once

#include <vector>

#include "constants/parts.hpp"
#include "models/handpan/pattern_hit.hpp"
#include "models/time_signature.hpp"

namespace grms::handpan
{
// a pattern of a hand pan's part (GRM Hand Pan's Hand Pan Roll): bars of steps, and on them the hits drawn on the fields
struct Pattern
{
    TimeSignature signature;
    int steps_per_beat = parts::STEPS_PER_BEAT_DEFAULT; // steps in one beat of the signature (its denominator's note)
    int bars = 1;
    std::vector<PatternHit> hits;

    int steps_per_bar() const { return signature.numerator * steps_per_beat; }
    int step_count() const { return bars * steps_per_bar(); }
    double step_beats() const { return parts::QUARTER_NOTE / signature.denominator / steps_per_beat; } // quarter notes
    double length_beats() const { return step_count() * step_beats(); }

    bool operator==(const Pattern&) const = default;
};
} // namespace grms::handpan
