// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// A Feel recipe (models/feel/lane_recipe.hpp) as a JSON value, and back, for the instrument it writes on: its lane and
// the lane it follows by name, its shape by name, so that a recipe saved today reads the same when the instrument
// gains lanes or shapes. Every value read is checked (kit/json_reader.hpp): a lane or shape it does not have, a
// setting out of its range refuse it, saying where ("shape"). A setting missing takes its default. Shared by a
// profile (modules/feel/profile_json.hpp) and a part's lanes (modules/feel/lanes_json.hpp).
#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <optional>
#include <string>
#include <utility>

#include "constants/feel.hpp"
#include "kit/json_error.hpp"
#include "kit/json_reader.hpp"
#include "kit/json_value.hpp"
#include "models/feel/lane_recipe.hpp"
#include "modules/feel/feel_instrument.hpp"

namespace grms::feel
{
class RecipeJson : private JsonReader
{
public:
    static JsonValue of(const LaneRecipe& r, const FeelInstrument& instrument)
    {
        JsonValue recipe = JsonValue::object()
                               .set("lane", JsonValue::of(std::string(instrument.lanes()[r.lane].name)))
                               .set("shape", JsonValue::of(r.shape))
                               .set("start", JsonValue::of(r.start))
                               .set("end", JsonValue::of(r.end))
                               .set("bend", JsonValue::of(r.bend))
                               .set("variation", JsonValue::of(r.variation))
                               .set("smooth", JsonValue::of(r.smooth))
                               .set("amount", JsonValue::of(r.amount))
                               .set("phase", JsonValue::of(r.phase))
                               .set("seed", JsonValue::of(static_cast<double>(r.seed)))
                               .set("mode", name(r.mode, MODES));
        if (r.source)
            recipe.set("follows", JsonValue::of(std::string(instrument.lanes()[*r.source].name)))
                .set("link", JsonValue::of(r.link));
        return recipe;
    }

    static LaneRecipe recipe(const JsonValue& item, const FeelInstrument& instrument)
    {
        LaneRecipe r;
        r.lane = inside("lane", [&] { return lane(item.at("lane"), instrument); });
        r.shape = inside("shape", [&] {
            const std::string& shape = item.at("shape").as_text();
            if (instrument.shape(r.lane, shape) == nullptr)
                throw JsonError(": \"" + shape + "\" is not a shape of its lane");
            return shape;
        });
        r.start = number(item, "start", r.start, 0.0, 1.0);
        r.end = number(item, "end", r.end, 0.0, 1.0);
        r.bend = number(item, "bend", r.bend, -1.0, 1.0);
        r.variation = number(item, "variation", r.variation, 0.0, 1.0);
        r.smooth = number(item, "smooth", r.smooth, 0.0, 1.0);
        r.amount = number(item, "amount", r.amount, 0.0, 1.0);
        r.phase = number(item, "phase", r.phase, -ANY, ANY);
        r.seed = static_cast<std::uint64_t>(integer(item, "seed", 0, 0, static_cast<long long>(LARGEST_SEED)));
        r.mode = choice(item, "mode", r.mode, MODES);
        if (const JsonValue* follows = item.find("follows"))
        {
            r.source = inside("follows", [&] {
                const std::size_t source = lane(*follows, instrument);
                if (source == r.lane)
                    throw JsonError(": a lane cannot follow itself");
                return source;
            });
            r.link = number(item, "link", r.link, -1.0, 1.0);
        }
        return r;
    }

    // the lane of `instrument` a text names
    static std::size_t lane(const JsonValue& value, const FeelInstrument& instrument)
    {
        const std::string& named = value.as_text();
        const std::optional<std::size_t> found = instrument.lane(named);
        if (!found)
            throw JsonError(": \"" + named + "\" is not one of its lanes");
        return *found;
    }

private:
    static constexpr double ANY = std::numeric_limits<double>::max();
    static constexpr std::array<std::pair<RecipeMode, const char*>, 2> MODES{
        {{RecipeMode::replace, "replace"}, {RecipeMode::add, "add"}}};
};
} // namespace grms::feel
