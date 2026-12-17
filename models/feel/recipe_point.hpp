// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// A knot a recipe wrote (models/feel/feel_zone.hpp): what the recipe gave there, what the lane held before it, and
// the value drawn there by hand, if any, which outlives the recipe applied again.
#pragma once

#include <optional>

namespace grms::feel
{
struct RecipePoint
{
    double raw = 0.0;            // the recipe's value, in the lane's units
    double under = 0.0;          // the lane's value before the recipe
    std::optional<double> edit;  // drawn by hand

    bool operator==(const RecipePoint&) const = default;
};
} // namespace grms::feel
