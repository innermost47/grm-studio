// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// What the scene solver is asked (scene/scene_solver.hpp): the room, its air, the head heard through and the sample
// rate, which the room's design depends on; the listener's pose and the sources', which their paths depend on.
#pragma once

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

    bool operator==(const SceneRequest&) const = default;
};
} // namespace grms
