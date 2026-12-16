// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// A finger laid on an instrument of the room as it shows it (app/room/touch_marks.hpp): a muted note's, or the one a
// harmonic is struck under; where, by which hand, how hard it presses.
#pragma once

#include <cstddef>

#include "models/hand.hpp"
#include "models/touch_point.hpp"

namespace grms::ui
{
struct FingerMark
{
    std::size_t instrument = 0;
    int note = 0;
    TouchPoint point{};
    Hand hand = Hand::right;
    double force = 0.0; // N
};
} // namespace grms::ui
