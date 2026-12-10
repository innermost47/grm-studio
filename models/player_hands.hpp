// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once

#include "constants/finger.hpp"
#include "models/hand.hpp"

namespace grms
{
// the player of a two-handed instrument (from GRM Hand Pan): which hand leads, how fast the weaker hand's fingertip is
// (relative to the stronger one's: 1 both alike), how often a finger strikes again at most (Hz)
struct PlayerHands
{
    Handedness handedness = Handedness::right_handed;
    double weak_hand_speed = 1.0;
    double tap_rate = finger::TAP_RATE.value;

    bool operator==(const PlayerHands&) const = default;
};
} // namespace grms
