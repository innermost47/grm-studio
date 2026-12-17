// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// What a didgeridoo plays along a song: where each of its parts plays (models/part_schedule.hpp) and each part as its
// player articulates it in front of the bore (instruments/didgeridoo/part_performance.hpp), made off the audio thread.
// Read at a beat of the clock: the part playing there, from where its stretch began (nothing where none plays, nor
// while the clock stands still).
#pragma once

#include <cmath>
#include <cstddef>
#include <utility>
#include <vector>

#include "constants/transport.hpp"
#include "instruments/didgeridoo/part_performance.hpp"
#include "models/clock_block.hpp"
#include "models/didgeridoo/playing.hpp"
#include "models/part_schedule.hpp"

namespace grms::didgeridoo
{
class DidgeridooSong
{
public:
    DidgeridooSong(PartSchedule schedule, std::vector<PartPerformance> parts)
        : schedule_(std::move(schedule)), parts_(std::move(parts))
    {
    }

    // what the player does `samples` after the start of `block`
    Playing at(const ClockBlock& block, double samples) const
    {
        if (!block.playing || block.tempo <= 0.0 || schedule_.length_beats <= 0.0)
            return {};
        double beat = block.start_beat + samples * block.beats_per_sample;
        if (schedule_.loop)
            beat = std::fmod(beat, schedule_.length_beats);
        for (const ScheduledPart& stretch : schedule_.parts)
            if (beat >= stretch.start && beat < stretch.end && stretch.part >= 0 &&
                static_cast<std::size_t>(stretch.part) < parts_.size())
                return parts_[static_cast<std::size_t>(stretch.part)].at(beat - stretch.start,
                                                                         transport::SECONDS_PER_MINUTE / block.tempo);
        return {};
    }

private:
    PartSchedule schedule_;
    std::vector<PartPerformance> parts_;
};
} // namespace grms::didgeridoo
