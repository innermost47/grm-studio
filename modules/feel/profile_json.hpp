// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// A Feel profile (models/feel/feel_profile.hpp) as a JSON value, and back, for the instrument it is made for: lanes and
// the lanes they follow written by name, shapes by name, so that a profile saved today reads the same when the
// instrument gains lanes or shapes. Every value read is checked (kit/json_reader.hpp): a profile made for another
// instrument, a lane or shape it does not have, a setting out of its range refuse the whole profile, saying where
// ("recipes[2].shape"). A setting missing takes its default.
#pragma once

#include <array>
#include <cstdint>
#include <limits>
#include <optional>
#include <string>
#include <utility>

#include "constants/feel.hpp"
#include "kit/json_error.hpp"
#include "kit/json_reader.hpp"
#include "kit/json_value.hpp"
#include "models/feel/feel_profile.hpp"
#include "modules/feel/feel_instrument.hpp"

namespace grms::feel
{
class ProfileJson : private JsonReader
{
public:
    static JsonValue of(const FeelProfile& profile, const FeelInstrument& instrument)
    {
        JsonValue recipes = JsonValue::array();
        for (const LaneRecipe& r : profile.recipes)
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
            recipes.push(std::move(recipe));
        }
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
        read.recipes =
            list<LaneRecipe>(value, "recipes", [&](const JsonValue& item) { return recipe(item, instrument); });
        return read;
    }

private:
    static constexpr double ANY = std::numeric_limits<double>::max();
    static constexpr std::array<std::pair<RecipeMode, const char*>, 2> MODES{
        {{RecipeMode::replace, "replace"}, {RecipeMode::add, "add"}}};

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

    static std::size_t lane(const JsonValue& value, const FeelInstrument& instrument)
    {
        const std::string& named = value.as_text();
        const std::optional<std::size_t> found = instrument.lane(named);
        if (!found)
            throw JsonError(": \"" + named + "\" is not one of its lanes");
        return *found;
    }
};
} // namespace grms::feel
