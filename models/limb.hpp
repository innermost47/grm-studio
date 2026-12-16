// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once

namespace grms
{
// what a player plays with: two hands, two feet, the mouth (lips, breath), the voice (apart from the mouth: one sings
// into a didjeridoo, not into a flute played at once)
enum class Limb
{
    left_hand,
    right_hand,
    left_foot,
    right_foot,
    mouth,
    voice
};

inline constexpr int LIMB_COUNT = 6;
} // namespace grms
