// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once

#include <vector>

#include "models/part_gesture.hpp"

namespace grms
{
// a part ready for the audio thread: its gestures (by beat), looped every `length_beats` quarter notes
struct CompiledPart
{
    std::vector<PartGesture> gestures;
    double length_beats = 0.0;
};
} // namespace grms
