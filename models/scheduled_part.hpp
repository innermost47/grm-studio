// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once

namespace grms
{
// a part an instrument plays over a stretch of the song (models/part_schedule.hpp): from `start` to `end`, quarter
// notes of the song's clock, from its own start (looped within the stretch when it is shorter)
struct ScheduledPart
{
    double start = 0.0;
    double end = 0.0;
    int part = 0;

    bool operator==(const ScheduledPart&) const = default;
};
} // namespace grms
