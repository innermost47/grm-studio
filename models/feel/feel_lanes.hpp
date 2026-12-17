// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// The Feel lanes of a part: for each lane its instrument describes (models/feel/lane_spec.hpp), in the same order,
// its knots, constants/feel.hpp's KNOTS_PER_BEAT in a quarter note, as long as the part. They loop with it.
#pragma once

#include <vector>

namespace grms::feel
{
struct FeelLanes
{
    std::vector<std::vector<double>> knots; // [lane][knot]

    bool operator==(const FeelLanes&) const = default;
};
} // namespace grms::feel
