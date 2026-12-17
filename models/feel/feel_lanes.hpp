// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// The Feel lanes of a part: for each lane its instrument describes (models/feel/lane_spec.hpp), in the same order,
// its knots, constants/feel.hpp's KNOTS_PER_BEAT in a quarter note, as long as the part, looping with it; and the
// zones recipes wrote (models/feel/feel_zone.hpp), at most one on a knot of a lane.
#pragma once

#include <vector>

#include "models/feel/feel_zone.hpp"

namespace grms::feel
{
struct FeelLanes
{
    std::vector<std::vector<double>> knots; // [lane][knot]
    std::vector<FeelZone> zones;

    bool operator==(const FeelLanes&) const = default;
};
} // namespace grms::feel
