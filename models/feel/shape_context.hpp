// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// Where a knot stands when a shape is asked its value there (models/feel/lane_shape.hpp): along the zone being
// written, in the part, in its bar; and the recipe's dice, for a shape that draws.
#pragma once

#include <cstddef>

#include "kit/dice.hpp"

namespace grms::feel
{
struct ShapeContext
{
    double x = 0.0;             // 0 to 1 across the zone, bent by the recipe
    double beat = 0.0;          // quarter notes from the part's start
    double in_bar = 0.0;        // beats of the signature from the bar's start
    int beats_per_bar = 4;      // the signature's numerator
    std::size_t bar = 0;        // from the part's start
    int level = 0;              // modules/feel/meter_levels.hpp
    std::size_t knot = 0;       // from the part's start
    const Dice* dice = nullptr; // the recipe's
};
} // namespace grms::feel
