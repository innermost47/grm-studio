// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// An instrument in a room, rendered offline while it or the listener moves (scene/scene_designer.hpp,
// scene/room_scene.hpp): every scene::OFFLINE_REDESIGN_SECONDS, the motion gives the poses, each point the instrument
// radiates from is designed again where the instrument carries it (scene/instrument_points.hpp), and the scene plays
// on. A lone source is an instrument of one point at its middle. The scene is prepared for a point's budget, or the
// room's most paths when the budget is larger (every image kept).
#pragma once

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <functional>
#include <stdexcept>
#include <vector>

#include "constants/scene.hpp"
#include "models/audio_buffer.hpp"
#include "models/instrument_placement.hpp"
#include "models/pose.hpp"
#include "models/source_placement.hpp"
#include "scene/instrument_points.hpp"
#include "scene/room/tail_send_design.hpp"
#include "scene/room_scene.hpp"
#include "scene/scene_designer.hpp"
#include "scene/sources/directivity.hpp"

namespace grms
{
class MovingSceneRender
{
public:
    // where the instrument and the listener are `seconds` after the start
    using Motion = std::function<void(double seconds, Pose& instrument, Pose& listener)>;

    // `signals.channels[i]` played from the instrument's point i (its pose is the motion's), each point heard along
    // `budget` paths at most
    static AudioBuffer render(const SceneDesigner& designer, InstrumentPlacement instrument, const AudioBuffer& signals,
                              const Motion& motion, std::size_t budget)
    {
        const std::size_t points = instrument.points.size();
        if (points == 0 || signals.channels.size() != points)
            throw std::invalid_argument("an instrument plays one signal from each of its points");
        const std::size_t length = signals.channels.front().size();
        for (const std::vector<float>& signal : signals.channels)
            if (signal.size() != length)
                throw std::invalid_argument("an instrument's signals last as long as one another");
        const double rate = designer.sample_rate();
        const int block = std::max(1, static_cast<int>(std::lround(scene::OFFLINE_REDESIGN_SECONDS * rate)));
        const auto step = static_cast<std::size_t>(block);
        std::vector<TailSendDesign::Gains> radiated;
        for (const SourcePlacement& point : instrument.points)
            radiated.push_back(designer.radiated(*point.directivity));
        RoomScene scene;
        const std::size_t paths = std::min(budget, designer.max_paths());
        scene.prepare(rate, designer.air(), points, paths, points * paths, designer.max_delay(), block);
        scene.set(designer.room());

        AudioBuffer out;
        out.sample_rate = rate;
        out.channels.assign(2, std::vector<float>(length, 0.0f));
        Pose listener;
        std::vector<SourcePlacement> placed;
        std::vector<const float*> heard(points);
        for (std::size_t at = 0; at < length; at += step)
        {
            motion(static_cast<double>(at) / rate, instrument.pose, listener);
            placed.clear();
            InstrumentPoints::place(instrument, placed);
            for (std::size_t p = 0; p < points; ++p)
            {
                scene.set(p, designer.source(placed[p].pose, *placed[p].directivity, radiated[p], listener, budget));
                heard[p] = signals.channels[p].data() + at;
            }
            const int count = static_cast<int>(std::min(step, length - at));
            scene.render(heard, out.channels[0].data() + at, out.channels[1].data() + at, count);
        }
        return out;
    }
};
} // namespace grms
