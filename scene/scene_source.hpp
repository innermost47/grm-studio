// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// One source of a room, played on the audio thread (models/source_design.hpp): its past written once into one delay
// line, read by each of its paths up to the mixing time (scene/listener/binaural_path.hpp) and by its send into the
// room's late reverberation (scene/room/tail_input.hpp). Each image keeps its path from one design to the next
// (scene/path_slots.hpp): its delay glides, its responses crossfade. The first design starts at once; after it, an
// image a design brings fades in, its delay taken at once, and one it no longer has fades out. Its paths come from the
// scene's pool (scene/path_pool.hpp), taken as images enter and given back once faded out; it adds them in the order
// of its slots, whichever paths of the pool they are. With more images than slots or paths to play them, the nearest
// play (a design lists them nearest first). prepare() allocates; the rest allocates nothing.
#pragma once

#include <cstddef>
#include <cstdint>
#include <optional>
#include <span>
#include <vector>

#include "kit/delay_line.hpp"
#include "models/source_design.hpp"
#include "models/source_path.hpp"
#include "scene/listener/binaural_path.hpp"
#include "scene/path_pool.hpp"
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
        pooled_.assign(paths, NONE);
        slots_.prepare(paths);
        send_.prepare(sample_rate);
        started_ = false;
    }

    // `design` played from now on, its paths taken from `pool`
    void set(const SourceDesign& design, PathPool& pool)
    {
        const std::span<const SourcePath> paths = design.paths;
        slots_.assign(
            paths, [&](std::size_t p, std::size_t slot) { pool[pooled_[slot]].set(paths[p].response); },
            [&](std::size_t p, std::size_t slot) {
                const std::optional<std::size_t> taken = pool.take();
                if (!taken)
                    return false;
                pooled_[slot] = static_cast<std::uint32_t>(*taken);
                if (started_)
                    pool[*taken].enter(paths[p].response, history_);
                else
                    pool[*taken].set(paths[p].response);
                return true;
            },
            [&](std::size_t slot) { pool[pooled_[slot]].fade_out(); });
        send_.set(design.send);
        started_ = true;
    }

    // the source's `count` samples (no more than the block prepared): heard, added into each ear; sent, added into
    // the room's network input
    void render(const float* source, float* left, float* right, float* tail_input, int count, PathPool& pool)
    {
        history_.write(source, count);
        for (std::size_t slot = 0; slot < pooled_.size(); ++slot)
        {
            if (!slots_.occupied(slot))
                continue;
            BinauralPath& path = pool[pooled_[slot]];
            path.render(history_, left, right, count);
            if (slots_.leaving(slot) && path.silent())
            {
                slots_.release(slot);
                pool.give_back(pooled_[slot]);
                pooled_[slot] = NONE;
            }
        }
        send_.render(history_, tail_input, count);
    }

    // as prepared, never set: its paths given back to `pool`, its past and its send silent (the source of another
    // instrument from now on)
    void clear(PathPool& pool)
    {
        for (std::size_t slot = 0; slot < pooled_.size(); ++slot)
            if (pooled_[slot] != NONE)
            {
                pool.give_back(pooled_[slot]);
                pooled_[slot] = NONE;
            }
        slots_.clear();
        history_.clear();
        send_.forget();
        started_ = false;
    }

    // its past and its send silent (its paths are the pool's to silence)
    void silence()
    {
        history_.clear();
        send_.silence();
    }

private:
    static constexpr std::uint32_t NONE = UINT32_MAX;

    DelayLine history_;
    std::vector<std::uint32_t> pooled_; // the pool's path each slot plays
    PathSlots slots_;
    TailInput send_;
    bool started_ = false;
};
} // namespace grms
