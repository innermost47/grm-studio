// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// The didgeridoo a solver worker is asked for (instruments/didgeridoo/didgeridoo_solver.hpp): the bore the composer
// chose, its walls, the tree that ate it (a seed: one tree, one bore), and the air it sounds in.
#pragma once

#include <cstdint>

#include "models/air_conditions.hpp"
#include "models/didgeridoo/bore_design.hpp"
#include "models/didgeridoo/bore_wall.hpp"

namespace grms::didgeridoo
{
struct BoreRequest
{
    BoreDesign design{};
    BoreWall wall = BoreWall::smooth;
    std::uint64_t tree = 0; // the termites' seed, when eaten
    AirConditions air{};

    bool operator==(const BoreRequest&) const = default;
};
} // namespace grms::didgeridoo
