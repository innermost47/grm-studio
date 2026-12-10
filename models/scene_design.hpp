// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// What the scene solver gives the audio thread (scene/scene_solver.hpp, scene/room_scene.hpp): the room's design and
// each source's, in the order of the request. Each design carries a revision: the same number as the last design's
// when the solver kept it as it was, a new one when it designed it again; the audio thread sets only what changed, so
// a source the request did not touch is not faded into itself. Two scene designs are equal when they sound the same:
// their revisions are not compared.
#pragma once

#include <cstdint>
#include <vector>

#include "models/room_design.hpp"
#include "models/source_design.hpp"

namespace grms
{
struct SceneDesign
{
    RoomDesign room;
    std::vector<SourceDesign> sources;
    std::uint64_t room_revision = 0;
    std::vector<std::uint64_t> source_revisions; // one per source

    bool operator==(const SceneDesign& other) const { return room == other.room && sources == other.sources; }
};
} // namespace grms
