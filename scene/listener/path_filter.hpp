// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// What the obstacles along a path leave of the sound's pressure at a frequency (the walls it is reflected by...).
// Read on the solver thread only, when a path is designed (scene/listener/path_designer.hpp).
#pragma once

namespace grms
{
class PathFilter
{
public:
    virtual ~PathFilter() = default;

    virtual double gain(double frequency) const = 0;
};
} // namespace grms
