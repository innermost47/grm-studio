// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// One source of a room, played on the audio thread (models/source_design.hpp): each of its paths up to the mixing
// time (scene/listener/binaural_path.hpp), heard at once, and its send into the room's late reverberation
// (scene/room/tail_input.hpp). A design with fewer paths than the one playing fades the others out; one with more
// paths than prepared plays the nearest ones (a design lists them nearest first). prepare() allocates; the rest
// allocates nothing.
#pragma once

#include <algorithm>
#include <cstddef>
#include <vector>

#include "models/source_design.hpp"
#include "scene/listener/binaural_path.hpp"
#include "scene/room/tail_input.hpp"

namespace grms
{
class SceneSource
{
public:
    // up to `paths` paths, none of them nor the send delayed more than `max_delay` seconds
    void prepare(double sample_rate, std::size_t paths, double max_delay)
    {
        paths_ = std::vector<BinauralPath>(paths);
        for (BinauralPath& path : paths_)
            path.prepare(sample_rate, max_delay);
        send_.prepare(sample_rate, max_delay);
        playing_ = 0;
    }

    void set(const SourceDesign& design)
    {
        const std::size_t count = std::min(design.paths.size(), paths_.size());
        for (std::size_t p = 0; p < count; ++p)
            paths_[p].set(design.paths[p]);
        for (std::size_t p = count; p < playing_; ++p)
            paths_[p].fade_out();
        playing_ = std::max(playing_, count);
        send_.set(design.send);
    }

    // the source's `count` samples: heard, added into each ear; sent, added into the room's network input
    void render(const float* source, float* left, float* right, float* tail_input, int count)
    {
        for (std::size_t p = 0; p < playing_; ++p)
            paths_[p].render(source, left, right, count);
        send_.render(source, tail_input, count);
    }

    void silence()
    {
        for (BinauralPath& path : paths_)
            path.silence();
        send_.silence();
    }

private:
    std::vector<BinauralPath> paths_;
    TailInput send_;
    std::size_t playing_ = 0; // the paths a design has set, faded out or not
};
} // namespace grms
