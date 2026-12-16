// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// A room and its sources at the listener's ears, on the audio thread: each source's paths
// (scene/scene_source.hpp), and the one late reverberation all of them send into (scene/room/room_tail.hpp). The
// designs come from the solver thread (scene/scene_designer.hpp). prepare() allocates; the rest allocates nothing.
//
// Each source is heard into its own buffers, then the sources are added in their order: given helper threads
// (kit/realtime_workers.hpp), the sources are heard in parallel, and the ears get the same bits whatever the number
// of threads. The sources' paths come from one pool (scene/path_pool.hpp): as many as the scene plays at once, not as
// many as each source could have. A source's design can be set at once, or staged: then it is set by the thread that hears the source,
// at the start of the next render, so that a scene whose sources all changed is set in parallel too.
#pragma once

#include <algorithm>
#include <cstddef>
#include <span>
#include <vector>

#include "kit/realtime_workers.hpp"
#include "models/air_conditions.hpp"
#include "models/room_design.hpp"
#include "models/source_design.hpp"
#include "scene/path_pool.hpp"
#include "scene/room/room_tail.hpp"
#include "scene/scene_source.hpp"

namespace grms
{
class RoomScene
{
public:
    // `sources` sources of up to `paths` paths each, `pool` paths at once in all, none delayed more than `max_delay`
    // seconds; render() works through its samples `block` at a time
    void prepare(double sample_rate, const AirConditions& air, std::size_t sources, std::size_t paths,
                 std::size_t pool, double max_delay, int block)
    {
        tail_.prepare(sample_rate, air);
        pool_.prepare(sample_rate, pool);
        sources_ = std::vector<SceneSource>(sources);
        for (SceneSource& source : sources_)
            source.prepare(sample_rate, paths, max_delay, std::max(1, block));
        tail_input_.assign(static_cast<std::size_t>(std::max(1, block)), 0.0f);
        heard_.assign(sources * HEARD * tail_input_.size(), 0.0f);
        staged_.assign(sources, nullptr);
    }

    // the threads that hear the sources with the audio thread; none (nullptr): the audio thread alone
    void use(RealtimeWorkers* workers) { workers_ = workers; }

    void set(const RoomDesign& design)
    {
        tail_.set(design.network);
        tail_.set(design.shape);
        tail_.set(design.ears);
    }

    void set(std::size_t source, const SourceDesign& design) { sources_[source].set(design, pool_); }

    // source `source` as prepared, never set (the source of another instrument from now on), its paths given back
    void clear(std::size_t source)
    {
        sources_[source].clear(pool_);
        staged_[source] = nullptr;
    }

    // the paths playing now, in all
    std::size_t paths_playing() const { return pool_.taken(); }

    // `design` set for `source` at the start of the next render, by the thread that hears it; it must live until
    // then. A design staged again before that replaces the first.
    void stage(std::size_t source, const SourceDesign& design) { staged_[source] = &design; }

    // `count` samples of each source (in the order prepared; the missing and null ones are not heard), heard: added into
    // each ear
    void render(std::span<const float* const> sources, float* left, float* right, int count)
    {
        const int block = static_cast<int>(tail_input_.size());
        const std::size_t playing = std::min(sources.size(), sources_.size());
        for (int done = 0; done < count; done += block)
        {
            const int n = std::min(block, count - done);
            const auto size = static_cast<std::size_t>(n);
            auto hear = [&](std::size_t s) {
                set_staged(s);
                if (sources[s] == nullptr)
                    return;
                float* heard = buffer(s, 0);
                std::fill_n(heard, HEARD * tail_input_.size(), 0.0f);
                sources_[s].render(sources[s] + done, heard, buffer(s, 1), buffer(s, 2), n, pool_);
            };
            if (workers_ != nullptr && playing > 1)
                workers_->run(playing, hear);
            else
                for (std::size_t s = 0; s < playing; ++s)
                    hear(s);
            std::fill_n(tail_input_.begin(), n, 0.0f);
            for (std::size_t s = 0; s < playing; ++s)
                for (std::size_t i = 0; i < size && sources[s] != nullptr; ++i)
                {
                    left[static_cast<std::size_t>(done) + i] += buffer(s, 0)[i];
                    right[static_cast<std::size_t>(done) + i] += buffer(s, 1)[i];
                    tail_input_[i] += buffer(s, 2)[i];
                }
            tail_.render(tail_input_.data(), left + done, right + done, n);
        }
        // the sources not heard this time still take what was staged for them, while it lives
        for (std::size_t s = playing; s < sources_.size(); ++s)
            set_staged(s);
    }

    void silence()
    {
        for (SceneSource& source : sources_)
            source.silence();
        pool_.silence();
        tail_.silence();
    }

private:
    // what each source gives: its left ear, its right ear, its send into the tail
    static constexpr std::size_t HEARD = 3;

    void set_staged(std::size_t source)
    {
        if (staged_[source] == nullptr)
            return;
        sources_[source].set(*staged_[source], pool_);
        staged_[source] = nullptr;
    }

    float* buffer(std::size_t source, std::size_t which)
    {
        return heard_.data() + (source * HEARD + which) * tail_input_.size();
    }

    RoomTail tail_;
    PathPool pool_;
    std::vector<SceneSource> sources_;
    std::vector<float> tail_input_;
    std::vector<float> heard_; // HEARD buffers of a block per source
    std::vector<const SourceDesign*> staged_; // each source's design to set at the next render, if any
    RealtimeWorkers* workers_ = nullptr;
};
} // namespace grms
