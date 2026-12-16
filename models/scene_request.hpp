// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// What the scene solver is asked (scene/scene_solver.hpp): the room, its air, the head heard through and the sample
// rate, which the room's design depends on; the listener's pose and the sources', which their paths depend on; how
// many paths the scene may be heard along, and in how much of the audio thread's time.
#pragma once

#include <cstddef>
#include <cstdint>
#include <optional>
#include <vector>

#include "models/air_conditions.hpp"
#include "models/listener_head.hpp"
#include "models/pose.hpp"
#include "models/scene_time.hpp"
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
    // the paths the whole scene is heard along at most (1 at least): the most energetic reflections, whichever source
    // they come from, each source keeping its direct sound whatever the budget (scene/path_allocation.hpp)
    std::size_t path_budget = 0;
    // the audio thread's time the scene may take (scene/time_budget.hpp): its paths stop where a bad block would no
    // longer fit; none, the path budget alone (offline renders)
    std::optional<SceneTime> time = std::nullopt;
    // the scene's source each of `sources` sounds through on the audio thread (session/audio_graph.hpp; none: its
    // index), and the revision of the graph's roster they are for (models/graph_roster.hpp)
    std::vector<std::size_t> places{};
    std::uint64_t roster = 0;

    bool operator==(const SceneRequest&) const = default;
};
} // namespace grms
