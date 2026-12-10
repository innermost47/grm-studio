// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// An instrument as the audio graph plays it (session/audio_graph.hpp): one output per point it radiates from, the
// gestures its player plays, the newest model its solver posted, taken at the start of a block. On the audio thread it never
// allocates, locks or solves; on the message thread it tells where its points are, in its own axes.
#pragma once

#include <cstdint>
#include <vector>

#include "models/gesture.hpp"
#include "models/source_placement.hpp"

namespace grms
{
class InstrumentVoice
{
public:
    virtual ~InstrumentVoice() = default;

    // message thread: the points it radiates from, in its own axes (models/instrument_placement.hpp); none before its
    // first model
    virtual std::vector<SourcePlacement> points() const = 0;

    // the most points it may radiate from, whatever its model (the graph's buffers are sized once)
    virtual int max_points() const = 0;

    // audio thread, at the start of each block: the newest model solved; the points it radiates from now
    virtual int update() = 0;

    // audio thread: a gesture played now, if its player can (an instrument's player has its limits)
    virtual void play(const Gesture& gesture) = 0;

    // any thread but the audio one: the gestures its player could not play since it was last asked
    virtual std::uint64_t refused() = 0;

    // audio thread: `count` samples, each point written into its output (as many as update() said)
    virtual void render(float* const* points, int count) = 0;

    // audio thread: every sound stopped
    virtual void silence() = 0;
};
} // namespace grms
