// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once

namespace grms
{
// a player's hands (from GRM Hand Pan)
enum class Hand
{
    left,
    right
};

// who plays a gesture: the hand given (by the player, or a part compiled), or the one the instrument's player
// chooses
enum class HandChoice
{
    automatic,
    left,
    right
};

enum class Handedness
{
    right_handed,
    left_handed
};
} // namespace grms
