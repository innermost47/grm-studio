// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once

#include "models/gesture.hpp"

namespace grms
{
// a gesture of a part, on its beat: a few milliseconds early for the graces of a flam
struct PartGesture
{
    double beat = 0.0;   // quarter notes from the start of the part
    double offset = 0.0; // s, added to the beat (negative: a grace before it)
    Gesture gesture;

    bool operator==(const PartGesture&) const = default;
};
} // namespace grms
