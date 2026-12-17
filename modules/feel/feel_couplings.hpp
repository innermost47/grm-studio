// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// The values the recipes' zones write (from GRM Guitar's GestureZones::resolve): at each knot, a point drawn by hand
// keeps its value; otherwise the recipe's, which, if it follows another lane, moves as that lane moves away from its
// neutral value, as a share of each lane's range, times the link (negative: the other way); then it meets what lay
// under it by its amount, replacing or adding (models/feel/recipe_mode.hpp). GRM Guitar pulled a follower towards
// the lane it follows instead: a breath following a voice fell whenever the voice was silent; here it is pushed by
// each call and comes back to the player's own breath between them. A lane followed is written before the lanes
// that follow it, knot by knot: two lanes may follow each other over different spans, never over the same knot (a
// cycle, refused). Only the zones' knots are written.
#pragma once

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <span>
#include <vector>

#include "models/feel/feel_lanes.hpp"
#include "models/feel/lane_spec.hpp"

namespace grms::feel
{
class FeelCouplings
{
public:
    // every zone's knots written, sources first; false (lanes untouched) if some knot holds a cycle
    static bool resolve(FeelLanes& lanes, std::span<const LaneSpec> specs)
    {
        if (!acyclic(lanes, specs.size()))
            return false;
        walk(lanes, specs.size(), [&](std::size_t lane, std::size_t knot, const FeelZone& zone) {
            const RecipePoint& point = zone.points[knot - zone.first];
            const LaneRecipe& recipe = zone.recipe;
            const double followed = recipe.source ? lanes.knots[*recipe.source][knot] : 0.0;
            lanes.knots[lane][knot] =
                value(specs[lane], recipe, point, recipe.source ? &specs[*recipe.source] : nullptr, followed);
        });
        return true;
    }

    // no knot where a lane follows, through others, itself; every source a lane other than its own
    static bool acyclic(const FeelLanes& lanes, std::size_t lane_count)
    {
        for (const FeelZone& zone : lanes.zones)
            if (zone.recipe.source && (*zone.recipe.source >= lane_count || *zone.recipe.source == zone.recipe.lane))
                return false;
        return walk(lanes, lane_count, [](std::size_t, std::size_t, const FeelZone&) {});
    }

    // a point's value: drawn by hand, or the recipe's (following `source`, whose value is `followed`) met with what
    // lay under it
    static double value(const LaneSpec& spec, const LaneRecipe& recipe, const RecipePoint& point,
                        const LaneSpec* source, double followed)
    {
        if (point.edit)
            return *point.edit;
        double target = point.raw;
        if (source != nullptr)
        {
            const double moved = (followed - source->neutral) / (source->high - source->low);
            target = std::clamp(point.raw + recipe.link * moved * (spec.high - spec.low), spec.low, spec.high);
        }
        const double departure = recipe.mode == RecipeMode::replace ? target - point.under : target - spec.neutral;
        return std::clamp(point.under + recipe.amount * departure, spec.low, spec.high);
    }

private:
    // visits every zone knot, a lane's source before it; false at the first cycle
    template <class Visit>
    static bool walk(const FeelLanes& lanes, std::size_t lane_count, Visit&& visit)
    {
        if (lanes.knots.empty())
            return true;
        const std::size_t count = lanes.knots.front().size();
        // the zone holding each knot of each lane, or none
        std::vector<std::vector<const FeelZone*>> held(lane_count, std::vector<const FeelZone*>(count, nullptr));
        for (const FeelZone& zone : lanes.zones)
            for (std::size_t knot = zone.first; knot < std::min(zone.end(), count); ++knot)
                held[zone.recipe.lane][knot] = &zone;
        enum class State
        {
            waiting,
            visiting,
            done
        };
        std::vector<State> states(lane_count);
        for (std::size_t knot = 0; knot < count; ++knot)
        {
            std::fill(states.begin(), states.end(), State::waiting);
            const auto reach = [&](const auto& self, std::size_t lane) -> bool {
                if (states[lane] == State::done)
                    return true;
                if (states[lane] == State::visiting)
                    return false;
                const FeelZone* zone = held[lane][knot];
                if (zone == nullptr)
                {
                    states[lane] = State::done;
                    return true;
                }
                states[lane] = State::visiting;
                if (zone->recipe.source && !self(self, *zone->recipe.source))
                    return false;
                visit(lane, knot, *zone);
                states[lane] = State::done;
                return true;
            };
            for (std::size_t lane = 0; lane < lane_count; ++lane)
                if (!reach(reach, lane))
                    return false;
        }
        return true;
    }
};
} // namespace grms::feel
