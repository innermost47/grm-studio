// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// A room and its sources at the listener's ears, on the audio thread: each source's paths
// (scene/scene_source.hpp), and the one late reverberation all of them send into (scene/room/room_tail.hpp). The
// designs come from the solver thread (scene/scene_designer.hpp). prepare() allocates; the rest allocates nothing.
#pragma once

#include <algorithm>
#include <cstddef>
#include <span>
#include <vector>

#include "models/air_conditions.hpp"
#include "models/room_design.hpp"
#include "models/source_design.hpp"
#include "scene/room/room_tail.hpp"
#include "scene/scene_source.hpp"

namespace grms
{
class RoomScene
{
public:
    // `sources` sources of up to `paths` paths each, none delayed more than `max_delay` seconds; render() works
    // through its samples `block` at a time
    void prepare(double sample_rate, const AirConditions& air, std::size_t sources, std::size_t paths,
                 double max_delay, int block)
    {
        tail_.prepare(sample_rate, air);
        sources_ = std::vector<SceneSource>(sources);
        for (SceneSource& source : sources_)
            source.prepare(sample_rate, paths, max_delay, std::max(1, block));
        tail_input_.assign(static_cast<std::size_t>(std::max(1, block)), 0.0f);
    }

    void set(const RoomDesign& design)
    {
        tail_.set(design.network);
        tail_.set(design.shape);
        tail_.set(design.ears);
    }

    void set(std::size_t source, const SourceDesign& design) { sources_[source].set(design); }

    // `count` samples of each source (in the order prepared; the missing ones are silent), heard: added into each ear
    void render(std::span<const float* const> sources, float* left, float* right, int count)
    {
        const int block = static_cast<int>(tail_input_.size());
        const std::size_t playing = std::min(sources.size(), sources_.size());
        for (int done = 0; done < count; done += block)
        {
            const int n = std::min(block, count - done);
            std::fill_n(tail_input_.begin(), n, 0.0f);
            for (std::size_t s = 0; s < playing; ++s)
                sources_[s].render(sources[s] + done, left + done, right + done, tail_input_.data(), n);
            tail_.render(tail_input_.data(), left + done, right + done, n);
        }
    }

    void silence()
    {
        for (SceneSource& source : sources_)
            source.silence();
        tail_.silence();
    }

private:
    RoomTail tail_;
    std::vector<SceneSource> sources_;
    std::vector<float> tail_input_;
};
} // namespace grms
