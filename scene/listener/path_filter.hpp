// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// What the obstacles along a path leave of the sound's pressure, at each frequency of the grid a path is designed on
// (PathDesigner::frequencies(), scene/listener/path_designer.hpp): what depends on frequency alone is worked out once
// for the grid, not again for every path. Read on the solver thread only, when a path is designed.
#pragma once

#include <cstddef>

namespace grms
{
class PathFilter
{
public:
    virtual ~PathFilter() = default;

    // at the grid's frequency `bin`
    virtual double gain(std::size_t bin) const = 0;
};
} // namespace grms
