// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once

#include <vector>

#include "models/compiled_part.hpp"
#include "models/handpan/sound_model.hpp"
#include "models/touch_target.hpp"

namespace grms::handpan
{
// one hand pan of a player in a rehearsal (instruments/handpan/part_rehearsal.hpp): its model, where each of its fields
// stands in the room (empty: no travel), what it plays (its song: the gestures of a section, or of a part alone)
struct RehearsedPan
{
    const SoundModel* sound = nullptr; // outlives the rehearsal
    std::vector<TouchTarget> targets;
    CompiledPart song;
};
} // namespace grms::handpan
