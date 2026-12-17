// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// A Feel profile: recipes written together over a span, in order (a dingo's howl: the voice, its pitch, the lips, the
// breath pushed with it), named, for one kind of instrument. A recipe saved alone is a profile of one. The studio
// offers some for each instrument; the composer saves their own (modules/feel/profile_file.hpp).
#pragma once

#include <string>
#include <vector>

#include "models/feel/lane_recipe.hpp"

namespace grms::feel
{
struct FeelProfile
{
    std::string name;
    std::string instrument; // the kind it is made for (modules/feel/feel_instrument.hpp)
    std::vector<LaneRecipe> recipes;

    bool operator==(const FeelProfile&) const = default;
};
} // namespace grms::feel
