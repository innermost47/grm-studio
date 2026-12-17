// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// A recipe that writes a span of a lane (from GRM Guitar's models::Gesture): a shape of the lane's instrument, named
// (a recipe saved in a file keeps its meaning when the catalogue grows), and its settings, each a slider; and the
// lane it may follow (modules/feel/feel_couplings.hpp).
#pragma once

#include <cstddef>
#include <cstdint>
#include <optional>
#include <string>

#include "models/feel/recipe_mode.hpp"

namespace grms::feel
{
struct LaneRecipe
{
    std::size_t lane = 0;
    std::string shape;
    double start = 0.0;     // the shape's 0, as a share of the lane's range
    double end = 1.0;       // its 1
    double bend = 0.0;      // -1 to 1: the shape's time pressed early (-) or late (+)
    double variation = 0.0; // 0 to 1: how far the movement takes it
    double smooth = 0.5;    // 0 rough to 1 slow
    double amount = 1.0;    // 0 to 1: how much it writes over what was there
    double phase = 0.0;     // where along the movement
    std::uint64_t seed = 0; // the dice of a shape that draws
    RecipeMode mode = RecipeMode::replace;
    std::optional<std::size_t> source; // the lane it follows, if any
    double link = 1.0;                 // -1 to 1: how far it moves with it (+) or against it (-)

    bool operator==(const LaneRecipe&) const = default;
};
} // namespace grms::feel
