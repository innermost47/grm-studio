// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// A shape a recipe can write on a lane: its name, and its value at a knot from 0 to 1, which the recipe maps between
// its start and end (modules/feel/feel_editor.hpp). A pure function of where the knot stands: written again, it
// writes the same.
#pragma once

#include <string_view>

#include "models/feel/shape_context.hpp"

namespace grms::feel
{
struct LaneShape
{
    std::string_view name;
    double (*value)(const ShapeContext&);
};
} // namespace grms::feel
