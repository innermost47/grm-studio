// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// An instrument as the audio graph plays it (session/audio_graph.hpp): one output per point it radiates from, the
// newest model its solver posted, taken at the start of a block; its player (session/instrument_player.hpp) plays it. On the audio thread it never
// allocates, locks or solves; on the message thread it tells where its points are, in its own axes, and the modes the
// room's air may couple to another instrument's (session/sympathy/air_sympathy.hpp; none by default), and whether
// what its solver was last asked is solved (a voice without a solver always is).
#pragma once

#include <complex>
#include <cstddef>
#include <vector>

#include "models/resonance.hpp"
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

    // message thread: blocks until what its solver was asked is solved; whether it solved (a model to play)
    virtual void wait_idle() const {}
    virtual bool solved() const { return true; }

    // the most points it may radiate from, whatever its model (the graph's buffers are sized once)
    virtual int max_points() const = 0;

    // audio thread, at the start of each block: the newest model solved; the points it radiates from now
    virtual int update() = 0;

    // audio thread: `count` samples, each point written into its output (as many as update() said)
    virtual void render(float* const* points, int count) = 0;

    // message thread: its modes as the room's air meets them, in its newest model (none before it)
    virtual std::vector<Resonance> resonances() const { return {}; }

    // audio thread: a mode's complex velocity, by the index resonances() gave it, and a change of it
    virtual std::complex<double> resonance(std::size_t) const { return {}; }
    virtual void excite(std::size_t, std::complex<double>) {}

    // audio thread: every sound stopped
    virtual void silence() = 0;
};
} // namespace grms
