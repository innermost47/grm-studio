// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// A Feel profile written on a span (models/feel/feel_profile.hpp): each of its recipes in order
// (modules/feel/feel_editor.hpp), all or none: a profile made for another kind of instrument, or one of whose recipes
// is refused, changes nothing.
#pragma once

#include <cstddef>
#include <utility>

#include "models/feel/feel_lanes.hpp"
#include "models/feel/feel_profile.hpp"
#include "models/time_signature.hpp"
#include "modules/feel/feel_editor.hpp"
#include "modules/feel/feel_instrument.hpp"

namespace grms::feel
{
class FeelProfiles
{
public:
    static bool apply(FeelLanes& lanes, const FeelInstrument& instrument, const TimeSignature& signature,
                      const FeelProfile& profile, std::size_t from, std::size_t count)
    {
        if (profile.instrument != instrument.kind())
            return false;
        FeelLanes written = lanes;
        for (const LaneRecipe& recipe : profile.recipes)
            if (!FeelEditor::apply(written, instrument, signature, recipe, from, count))
                return false;
        lanes = std::move(written);
        return true;
    }

    // the lane a profile is about, where a roll files it: that of its first recipe (a dingo's howl: its voice)
    static std::size_t lane_of(const FeelProfile& profile)
    {
        return profile.recipes.empty() ? 0 : profile.recipes.front().lane;
    }
};
} // namespace grms::feel
