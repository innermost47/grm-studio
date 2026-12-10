// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once

#include <vector>

#include "models/touch_target.hpp"

namespace grms
{
// where a player's hands aim, in the room: each instrument they play (in the order they play them), each of its
// targets (a hand pan: its fields, the ding first). Made on the message thread, read on the audio thread
struct PlayerReach
{
    std::vector<std::vector<TouchTarget>> instruments;

    bool operator==(const PlayerReach&) const = default;
};
} // namespace grms
