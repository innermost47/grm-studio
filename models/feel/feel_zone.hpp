// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// A span of a lane written by a recipe (from GRM Guitar's models::GestureZone): the recipe, kept to be tuned again,
// the knot it starts on, and each knot's point.
#pragma once

#include <cstddef>
#include <vector>

#include "models/feel/lane_recipe.hpp"
#include "models/feel/recipe_point.hpp"

namespace grms::feel
{
struct FeelZone
{
    LaneRecipe recipe;
    std::size_t first = 0;
    std::vector<RecipePoint> points;

    std::size_t end() const { return first + points.size(); }

    bool operator==(const FeelZone&) const = default;
};
} // namespace grms::feel
