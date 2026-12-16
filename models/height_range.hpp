// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// The heights something may stand at, from the lowest to the highest (m above the floor): whether one is within them,
// and the nearest one within them.
#pragma once

#include <algorithm>

namespace grms
{
struct HeightRange
{
    double lowest = 0.0;
    double highest = 0.0;

    bool holds(double height) const { return height >= lowest && height <= highest; }
    double nearest(double height) const { return std::clamp(height, lowest, highest); }
};
} // namespace grms
