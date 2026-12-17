// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once

#include <vector>

#include "models/scheduled_part.hpp"

namespace grms
{
// which part an instrument plays when along the song (session/conductor/song_compiler.hpp), for the instruments whose
// parts are read along the clock rather than sent as gestures (a didgeridoo's Feel lanes): its stretches in the
// order of the song, none where it rests; `length_beats` the song's, looped over and over when `loop`
struct PartSchedule
{
    std::vector<ScheduledPart> parts;
    double length_beats = 0.0;
    bool loop = false;

    bool operator==(const PartSchedule&) const = default;
};
} // namespace grms
