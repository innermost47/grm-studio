// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// One source in a room, rendered offline while it or the listener moves (scene/scene_designer.hpp,
// scene/room_scene.hpp): every scene::OFFLINE_REDESIGN_SECONDS, the motion gives the poses, the source is designed
// again, and the scene plays on. The scene is prepared for the source's budget, or the room's most paths when the
// budget is larger (every image kept).
#pragma once

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <functional>
#include <span>
#include <vector>

#include "constants/scene.hpp"
#include "models/audio_buffer.hpp"
#include "models/pose.hpp"
#include "scene/room/tail_send_design.hpp"
#include "scene/room_scene.hpp"
#include "scene/scene_designer.hpp"
#include "scene/sources/directivity.hpp"

namespace grms
{
class MovingSceneRender
{
public:
    // where the source and the listener are `seconds` after the start
    using Motion = std::function<void(double seconds, Pose& source, Pose& listener)>;

    // `signal` played by a source radiating as `directivity` does, heard along `budget` paths at most
    static AudioBuffer render(const SceneDesigner& designer, const Directivity& directivity,
                              std::span<const float> signal, const Motion& motion, std::size_t budget)
    {
        const double rate = designer.sample_rate();
        const int block = std::max(1, static_cast<int>(std::lround(scene::OFFLINE_REDESIGN_SECONDS * rate)));
        const auto step = static_cast<std::size_t>(block);
        const TailSendDesign::Gains radiated = designer.radiated(directivity);
        RoomScene scene;
        scene.prepare(rate, designer.air(), 1, std::min(budget, designer.max_paths()), designer.max_delay(), block);
        scene.set(designer.room());

        AudioBuffer out;
        out.sample_rate = rate;
        out.channels.assign(2, std::vector<float>(signal.size(), 0.0f));
        Pose source, listener;
        for (std::size_t at = 0; at < signal.size(); at += step)
        {
            motion(static_cast<double>(at) / rate, source, listener);
            scene.set(0, designer.source(source, directivity, radiated, listener, budget));
            const int count = static_cast<int>(std::min(step, signal.size() - at));
            const float* sources[] = {signal.data() + at};
            scene.render(sources, out.channels[0].data() + at, out.channels[1].data() + at, count);
        }
        return out;
    }
};
} // namespace grms
