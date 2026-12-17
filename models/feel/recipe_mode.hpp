// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// How a recipe meets what its lane held before it, by its amount (modules/feel/feel_editor.hpp).
#pragma once

namespace grms::feel
{
enum class RecipeMode
{
    replace, // towards the recipe's values: the lane before, plus the amount of the way to them
    add      // the recipe's departure from the lane's neutral value, times the amount, added to the lane before
};
} // namespace grms::feel
