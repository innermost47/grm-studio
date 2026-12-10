// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once

#include "models/vector3.hpp"

namespace grms
{
// a place a player's hand aims at, in the room: a hand pan's tone field (its centre on the shell, its plate's width)
struct TouchTarget
{
    Vector3 centre;
    double width = 0.0; // m

    bool operator==(const TouchTarget&) const = default;
};
} // namespace grms
