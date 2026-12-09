// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// What the scene solver is asked (scene/scene_solver.hpp): the room, its air, the head heard through and the sample
// rate, which the room's design depends on; the listener's pose and the sources', which their paths depend on; how
// many paths each source may be heard along.
#pragma once

#include <cstddef>
#include <vector>

#include "models/air_conditions.hpp"
#include "models/listener_head.hpp"
#include "models/pose.hpp"
#include "models/shoebox_room.hpp"
#include "models/source_placement.hpp"

namespace grms
{
struct SceneRequest
{
    ShoeboxRoom room;
    AirConditions air;
    ListenerHead head = ListenerHead::kemar;
    double sample_rate = 0.0;
    Pose listener;
    std::vector<SourcePlacement> sources;
    std::size_t path_budget = 0; // paths each source is heard along at most (1 at least): what the audio thread affords

    bool operator==(const SceneRequest&) const = default;
};
} // namespace grms
