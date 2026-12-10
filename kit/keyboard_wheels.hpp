// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// A keyboard's two wheels as a player's expression (models/gesture.hpp): the pitch wheel a bend, -1 down to 1 up, 0
// exactly at its centre (constants/midi.hpp); the modulation wheel a press, 0 to 1.
#pragma once

#include <algorithm>

#include "constants/midi.hpp"

namespace grms
{
class KeyboardWheels
{
public:
    // a pitch wheel's 14-bit value as a bend: each half of its travel from the centre to its end
    static double bend(int value)
    {
        const int from_centre = std::clamp(value, 0, midi::PITCH_WHEEL_MAX) - midi::PITCH_WHEEL_CENTRE;
        const int half = from_centre < 0 ? midi::PITCH_WHEEL_CENTRE : midi::PITCH_WHEEL_MAX - midi::PITCH_WHEEL_CENTRE;
        return static_cast<double>(from_centre) / half;
    }

    // a modulation wheel's 7-bit value as a press
    static double press(int value)
    {
        return static_cast<double>(std::clamp(value, 0, midi::CONTROLLER_MAX)) / midi::CONTROLLER_MAX;
    }
};
} // namespace grms
