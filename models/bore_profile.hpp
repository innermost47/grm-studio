// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// An air column from the player's end to its open end: its segments in order, and how rough its walls are (beta of
// [F06] Eq. (4): about 2.4 smooth, more for rough walls).
#pragma once

#include <vector>

#include "models/bore_segment.hpp"

namespace grms
{
struct BoreProfile
{
    std::vector<BoreSegment> segments;
    double wall_loss;

    bool operator==(const BoreProfile&) const = default;
};
} // namespace grms
