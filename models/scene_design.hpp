// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// What the scene solver gives the audio thread (scene/scene_solver.hpp, scene/room_scene.hpp): the room's design and
// each source's, in the order of the request.
#pragma once

#include <vector>

#include "models/room_design.hpp"
#include "models/source_design.hpp"

namespace grms
{
struct SceneDesign
{
    RoomDesign room;
    std::vector<SourceDesign> sources;

    bool operator==(const SceneDesign&) const = default;
};
} // namespace grms
