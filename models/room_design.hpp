// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// What a room plays for every source, as one listener's head hears it (scene/scene_designer.hpp): the late
// reverberation's network, the shaping of what enters it, and the head's ear filters.
#pragma once

#include "models/tail_ears.hpp"
#include "models/tail_network.hpp"
#include "models/tail_shape.hpp"

namespace grms
{
struct RoomDesign
{
    TailNetwork network;
    TailShape shape;
    TailEars ears;

    bool operator==(const RoomDesign&) const = default;
};
} // namespace grms
