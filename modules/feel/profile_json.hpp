// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// A Feel profile (models/feel/feel_profile.hpp) as a JSON value, and back, for the instrument it is made for: its
// recipes (modules/feel/recipe_json.hpp), lanes and shapes by name, so that a profile saved today reads the same when
// the instrument gains lanes or shapes. Every value read is checked (kit/json_reader.hpp): a profile made for another
// instrument, a lane or shape it does not have, a setting out of its range refuse the whole profile, saying where
// ("recipes[2].shape"). A setting missing takes its default.
#pragma once

#include <string>
#include <utility>

#include "kit/json_error.hpp"
#include "kit/json_reader.hpp"
#include "kit/json_value.hpp"
#include "models/feel/feel_profile.hpp"
#include "modules/feel/feel_instrument.hpp"
#include "modules/feel/recipe_json.hpp"

namespace grms::feel
{
class ProfileJson : private JsonReader
{
public:
    static JsonValue of(const FeelProfile& profile, const FeelInstrument& instrument)
    {
        JsonValue recipes = JsonValue::array();
        for (const LaneRecipe& r : profile.recipes)
            recipes.push(RecipeJson::of(r, instrument));
        return JsonValue::object()
            .set("name", JsonValue::of(profile.name))
            .set("instrument", JsonValue::of(profile.instrument))
            .set("recipes", std::move(recipes));
    }

    static FeelProfile profile(const JsonValue& value, const FeelInstrument& instrument)
    {
        FeelProfile read;
        read.name = text(value, "name", "");
        read.instrument = text(value, "instrument", "");
        if (read.instrument != instrument.kind())
            throw JsonError("instrument: \"" + read.instrument + "\", not \"" + std::string(instrument.kind()) + "\"");
        read.recipes = list<LaneRecipe>(value, "recipes",
                                        [&](const JsonValue& item) { return RecipeJson::recipe(item, instrument); });
        return read;
    }
};
} // namespace grms::feel
