// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once

#include "models/gesture.hpp"

namespace grms
{
// a gesture of a part, on its beat: a few milliseconds early for the graces of a flam; the hit of its pattern it plays
// (its strike, or the lift of its finger), so that what the player does with it can be told back to the roll
struct PartGesture
{
    double beat = 0.0;   // quarter notes from the start of the part
    double offset = 0.0; // s, added to the beat (negative: a grace before it)
    Gesture gesture;
    int hit = -1; // the index of the hit in its pattern, -1 for none

    bool operator==(const PartGesture&) const = default;
};
} // namespace grms
