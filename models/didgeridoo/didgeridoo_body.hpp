// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once

#include <cstdint>
#include <vector>

#include "models/didgeridoo/bore_design.hpp"
#include "models/didgeridoo/bore_wall.hpp"
#include "models/didgeridoo/didgeridoo_part.hpp"

namespace grms::didgeridoo
{
// what a didgeridoo of the project is (models/instrument_body.hpp): the bore its composer chose, its walls and the
// tree that ate it (a seed: one tree, one bore), whether it leans on its support (installed so: too short to reach
// the floor from its player's lips), and the parts composed for it
struct DidgeridooBody
{
    BoreDesign design{};
    BoreWall wall = BoreWall::smooth;
    std::uint64_t tree = 0;
    bool supported = false;
    std::vector<DidgeridooPart> parts;

    bool operator==(const DidgeridooBody&) const = default;
};
} // namespace grms::didgeridoo
