// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// One source of a room, played on the audio thread (models/source_design.hpp): its past written once into one delay
// line, read by each of its paths up to the mixing time (scene/listener/binaural_path.hpp) and by its send into the
// room's late reverberation (scene/room/tail_input.hpp). Each image keeps its path from one design to the next
// (scene/path_slots.hpp): its delay glides, its responses crossfade. The first design starts at once; after it, an
// image a design brings fades in, its delay taken at once, and one it no longer has fades out. With more images than
// prepared paths, the nearest play (a design lists them nearest first). prepare() allocates; the rest allocates
// nothing.
#pragma once

#include <cstddef>
#include <span>
#include <vector>

#include "kit/delay_line.hpp"
#include "models/source_design.hpp"
#include "models/source_path.hpp"
#include "scene/listener/binaural_path.hpp"
#include "scene/path_slots.hpp"
#include "scene/room/tail_input.hpp"

namespace grms
{
class SceneSource
{
public:
    // up to `paths` paths, none of them nor the send delayed more than `max_delay` seconds, rendered `block` samples
    // at a time at most
    void prepare(double sample_rate, std::size_t paths, double max_delay, int block)
    {
        history_.prepare(BinauralPath::history(sample_rate, max_delay, block));
        paths_ = std::vector<BinauralPath>(paths);
        for (BinauralPath& path : paths_)
            path.prepare(sample_rate);
        slots_.prepare(paths);
        send_.prepare(sample_rate);
        started_ = false;
    }

    void set(const SourceDesign& design)
    {
        const std::span<const SourcePath> paths = design.paths;
        slots_.assign(
            paths, [&](std::size_t p, std::size_t slot) { paths_[slot].set(paths[p].response); },
            [&](std::size_t p, std::size_t slot) {
                if (started_)
                    paths_[slot].enter(paths[p].response, history_);
                else
                    paths_[slot].set(paths[p].response);
            },
            [&](std::size_t slot) { paths_[slot].fade_out(); });
        send_.set(design.send);
        started_ = true;
    }

    // the source's `count` samples (no more than the block prepared): heard, added into each ear; sent, added into
    // the room's network input
    void render(const float* source, float* left, float* right, float* tail_input, int count)
    {
        history_.write(source, count);
        for (std::size_t slot = 0; slot < paths_.size(); ++slot)
        {
            if (!slots_.occupied(slot))
                continue;
            paths_[slot].render(history_, left, right, count);
            if (slots_.leaving(slot) && paths_[slot].silent())
                slots_.release(slot);
        }
        send_.render(history_, tail_input, count);
    }

    void silence()
    {
        history_.clear();
        for (BinauralPath& path : paths_)
            path.silence();
        send_.silence();
    }

private:
    DelayLine history_;
    std::vector<BinauralPath> paths_;
    PathSlots slots_;
    TailInput send_;
    bool started_ = false;
};
} // namespace grms
