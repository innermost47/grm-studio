// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// A player in the audio graph (session/audio_graph.hpp): the one who plays one instrument or several
// (session/instrument_voice.hpp), with their limits (a hand pan player: two hands, the time of a finger, the travel of
// an arm). Gestures reach the instruments through them; one they cannot play is counted. The graph stops at the sample
// one of their fingers waits for. On the audio thread it never allocates, locks or solves.
#pragma once

#include <cstddef>
#include <cstdint>
#include <optional>
#include <vector>

#include "models/gesture.hpp"

namespace grms
{
class InstrumentPlayer
{
public:
    virtual ~InstrumentPlayer() = default;

    // the instruments it plays, as the graph numbers its voices, in its own order
    virtual const std::vector<std::size_t>& instruments() const = 0;

    // audio thread, at the start of each block, after the instruments took their models: its newest settings
    virtual void update() = 0;

    // audio thread: a gesture at sample `now`, on its instrument `instrument` (in its own order; none: whichever has
    // its note), played if the player can, counted if not
    virtual void play(const Gesture& gesture, std::optional<std::size_t> instrument, std::int64_t now) = 0;

    // audio thread: the next sample one of its fingers waits for, if one waits; what is due by `now`, played
    virtual std::optional<std::int64_t> next_due() const = 0;
    virtual void run_due(std::int64_t now) = 0;

    // any thread but the audio one: the gestures it could not play since it was last asked
    virtual std::uint64_t refused() = 0;
};
} // namespace grms
