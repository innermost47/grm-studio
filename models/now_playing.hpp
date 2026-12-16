// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// What the piece plays now (session/conductor/song_compiler.hpp, now): every repeat of the conductor as it is played,
// the place of the piece the clock is at, in quarter notes, and the repeat playing there (-1: none, or stopped). What
// the cards, the master card and the room show of it.
#pragma once

#include <cstddef>
#include <vector>

#include "models/repeat_span.hpp"

namespace grms
{
struct NowPlaying
{
    std::vector<RepeatSpan> repeats;
    double place = 0.0;
    int at = -1;

    // the repeat playing, or none
    const RepeatSpan* repeat() const { return at >= 0 ? &repeats[static_cast<std::size_t>(at)] : nullptr; }
    // how far through it the clock is, 0 to 1 (0 when none plays)
    double progress() const
    {
        const RepeatSpan* playing = repeat();
        return playing != nullptr && playing->length > 0.0 ? (place - playing->start) / playing->length : 0.0;
    }
};
} // namespace grms
