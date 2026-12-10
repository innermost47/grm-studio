// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once

#include "models/touch_point.hpp"
#include "models/touch_kind.hpp"

namespace grms::handpan
{
// one touch in time, as the offline renderer and the sequencer give it to the engine
struct TimedTouch
{
    double time;  // s
    int note;     // MIDI
    int velocity; // MIDI, 1-127
    TouchPoint point{};
    TouchKind kind = TouchKind::strike;
};
} // namespace grms::handpan
