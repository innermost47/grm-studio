// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// A path with nothing in its way: the direct sound.
#pragma once

#include "scene/listener/path_filter.hpp"

namespace grms
{
class Unfiltered final : public PathFilter
{
public:
    double gain(double) const override { return 1.0; }
};
} // namespace grms
