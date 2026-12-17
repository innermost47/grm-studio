// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// A part's Feel lanes (models/feel/feel_lanes.hpp) as a JSON value, and back, for the instrument they belong to: each
// lane's knots under its name, then the zones its recipes wrote (modules/feel/recipe_json.hpp), each with the knot it
// starts on and its points ([raw, under], with what was drawn by hand third when it was). A lane missing holds its
// neutral value all along; a lane the instrument does not have, a knot out of its lane's values, a lane of another
// length than the part, a zone out of the part or over another, a cycle of lanes following each other refuse them,
// saying where ("knots.Breath[3]").
#pragma once

#include <cstddef>
#include <optional>
#include <string>
#include <vector>

#include "constants/feel.hpp"
#include "kit/json_error.hpp"
#include "kit/json_reader.hpp"
#include "kit/json_value.hpp"
#include "models/feel/feel_lanes.hpp"
#include "models/feel/feel_zone.hpp"
#include "models/feel/recipe_point.hpp"
#include "modules/feel/feel_instrument.hpp"
#include "modules/feel/feel_part.hpp"
#include "modules/feel/recipe_json.hpp"

namespace grms::feel
{
class LanesJson : private JsonReader
{
public:
    static JsonValue of(const FeelLanes& lanes, const FeelInstrument& instrument)
    {
        JsonValue knots = JsonValue::object();
        for (std::size_t lane = 0; lane < lanes.knots.size(); ++lane)
        {
            JsonValue values = JsonValue::array();
            for (const double value : lanes.knots[lane])
                values.push(JsonValue::of(value));
            knots.set(std::string(instrument.lanes()[lane].name), std::move(values));
        }
        JsonValue zones = JsonValue::array();
        for (const FeelZone& zone : lanes.zones)
        {
            JsonValue points = JsonValue::array();
            for (const RecipePoint& p : zone.points)
            {
                JsonValue point = JsonValue::array().push(JsonValue::of(p.raw)).push(JsonValue::of(p.under));
                if (p.edit)
                    point.push(JsonValue::of(*p.edit));
                points.push(std::move(point));
            }
            zones.push(JsonValue::object()
                           .set("recipe", RecipeJson::of(zone.recipe, instrument))
                           .set("first", whole(static_cast<long long>(zone.first)))
                           .set("points", std::move(points)));
        }
        return JsonValue::object().set("knots", std::move(knots)).set("zones", std::move(zones));
    }

    // the lanes of a part `count` knots long
    static FeelLanes lanes(const JsonValue& value, const FeelInstrument& instrument, std::size_t count)
    {
        FeelLanes read = FeelPart::blank(instrument.lanes(), static_cast<double>(count) / KNOTS_PER_BEAT);
        inside("knots", [&] {
            for (const auto& [name, values] : member(value, "knots").members())
            {
                const std::size_t lane =
                    inside(name, [&] { return RecipeJson::lane(JsonValue::of(name), instrument); });
                read.knots[lane] = inside(name, [&] { return knots(values, instrument.lanes()[lane], count); });
            }
            return 0;
        });
        read.zones = list<FeelZone>(value, "zones", [&](const JsonValue& item) { return zone(item, instrument); });
        if (!FeelPart::fits(read, instrument.lanes()))
            throw JsonError("zones: a zone out of the part or over another, or lanes following each other round");
        return read;
    }

private:
    static std::vector<double> knots(const JsonValue& values, const LaneSpec& spec, std::size_t count)
    {
        const std::vector<JsonValue>& items = values.items();
        if (items.size() != count)
            throw JsonError(": " + std::to_string(items.size()) + " knots, the part has " + std::to_string(count));
        std::vector<double> read;
        for (std::size_t k = 0; k < items.size(); ++k)
            read.push_back(inside("[" + std::to_string(k) + "]", [&] {
                const double knot = items[k].as_number();
                if (knot < spec.low || knot > spec.high)
                    throw JsonError(": " + std::to_string(knot) + " out of its lane's values");
                return knot;
            }));
        return read;
    }

    static FeelZone zone(const JsonValue& item, const FeelInstrument& instrument)
    {
        FeelZone read;
        read.recipe = inside("recipe", [&] { return RecipeJson::recipe(item.at("recipe"), instrument); });
        read.first = static_cast<std::size_t>(integer(item, "first", 0, 0, static_cast<long long>(LARGEST_KNOT)));
        read.points = list<RecipePoint>(item, "points", [](const JsonValue& point) {
            const std::vector<JsonValue>& numbers = point.items();
            if (numbers.size() != 2 && numbers.size() != 3)
                throw JsonError(": a point is [raw, under] or [raw, under, drawn]");
            RecipePoint read_point{numbers[0].as_number(), numbers[1].as_number(), std::nullopt};
            if (numbers.size() == 3)
                read_point.edit = numbers[2].as_number();
            return read_point;
        });
        return read;
    }

    static constexpr long long LARGEST_KNOT = 1LL << 40;
};
} // namespace grms::feel
