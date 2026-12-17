// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// What the roll does to a part's Feel lanes (from GRM Guitar's gesture generator and gesture zones), common to every
// instrument:
//   apply   a recipe writes a span of a lane: its shape at each knot (models/feel/lane_shape.hpp), the time bent,
//           mapped from its start to its end of the lane's range, moved by its variation, met with what the lane held
//           by its amount (models/feel/recipe_mode.hpp); the zone keeps the recipe. Applied again on the same span, it
//           is the same recipe tuned: what lay under it stays under it; a recipe over part of another cuts that one,
//           both sides keeping theirs. Values drawn by hand under it are kept;
//   draw    values drawn by hand, kept in the zone they fall in;
//   reset   the hand's values forgotten, the recipe's back;
//   bake    the recipes forgotten over a span, the values kept.
// Nothing here runs on the audio thread.
#pragma once

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <span>
#include <utility>
#include <vector>

#include "constants/feel.hpp"
#include "kit/dice.hpp"
#include "models/feel/feel_lanes.hpp"
#include "models/feel/lane_recipe.hpp"
#include "models/time_signature.hpp"
#include "modules/feel/feel_instrument.hpp"
#include "modules/feel/feel_motion.hpp"
#include "modules/feel/meter_levels.hpp"

namespace grms::feel
{
class FeelEditor
{
public:
    // writes knots [from, from + count) of recipe.lane; false (nothing changed) if the recipe or the span is not one
    static bool apply(FeelLanes& lanes, const FeelInstrument& instrument, const TimeSignature& signature,
                      const LaneRecipe& recipe, std::size_t from, std::size_t count)
    {
        const std::span<const LaneSpec> specs = instrument.lanes();
        if (!valid(recipe) || recipe.lane >= specs.size() || recipe.lane >= lanes.knots.size() || count == 0 ||
            from + count > lanes.knots[recipe.lane].size())
            return false;
        const LaneShape* shape = instrument.shape(recipe.lane, recipe.shape);
        if (shape == nullptr)
            return false;
        const LaneSpec& spec = specs[recipe.lane];
        std::vector<double>& lane = lanes.knots[recipe.lane];
        FeelZone zone{recipe, from, std::vector<RecipePoint>(count)};
        const Dice dice(recipe.seed);
        const std::size_t knots_per_beat = MeterLevels::knots_per_beat(signature);
        const std::size_t knots_per_bar = knots_per_beat * static_cast<std::size_t>(signature.numerator);
        const double bend = std::exp2(BEND_POWER * recipe.bend);
        const double motion = MOTION_ROUGH + (MOTION_SMOOTH - MOTION_ROUGH) * recipe.smooth;
        for (std::size_t i = 0; i < count; ++i)
        {
            const std::size_t knot = from + i;
            const double x = count == 1 ? 1.0 : static_cast<double>(i) / static_cast<double>(count - 1);
            ShapeContext context;
            context.x = std::pow(x, bend);
            context.beat = static_cast<double>(knot) / KNOTS_PER_BEAT;
            context.in_bar = static_cast<double>(knot % knots_per_bar) / static_cast<double>(knots_per_beat);
            context.beats_per_bar = signature.numerator;
            context.bar = knot / knots_per_bar;
            context.level = MeterLevels::of(signature, knot);
            context.knot = knot;
            context.dice = &dice;
            const double moved = VARIATION_SPAN * FeelMotion::at(motion * context.beat, recipe.phase);
            const double share =
                recipe.start + (recipe.end - recipe.start) * shape->value(context) + recipe.variation * moved;
            zone.points[i] = {spec.low + (spec.high - spec.low) * std::clamp(share, 0.0, 1.0), lane[knot], {}};
        }
        for (const FeelZone& old : lanes.zones)
        {
            if (old.recipe.lane != recipe.lane)
                continue;
            const bool tuned = old.first == from && old.end() == from + count;
            for (std::size_t knot = std::max(from, old.first); knot < std::min(from + count, old.end()); ++knot)
            {
                const RecipePoint& before = old.points[knot - old.first];
                RecipePoint& point = zone.points[knot - from];
                point.edit = before.edit;
                if (tuned)
                    point.under = before.under;
            }
        }
        remove(lanes, recipe.lane, from, from + count);
        lanes.zones.push_back(std::move(zone));
        write(lanes, spec, lanes.zones.back(), from, from + count);
        return true;
    }

    // `values` drawn by hand on `lane` from `from`, held within the lane
    static void draw(FeelLanes& lanes, const FeelInstrument& instrument, std::size_t lane, std::size_t from,
                     std::span<const double> values)
    {
        const LaneSpec& spec = instrument.lanes()[lane];
        std::vector<double>& knots = lanes.knots[lane];
        for (std::size_t i = 0; i < values.size() && from + i < knots.size(); ++i)
        {
            const std::size_t knot = from + i;
            const double value = std::clamp(values[i], spec.low, spec.high);
            if (FeelZone* zone = zone_at(lanes, lane, knot))
                zone->points[knot - zone->first].edit = value;
            knots[knot] = value;
        }
    }

    // the values drawn by hand on `lane` over [from, to) forgotten, the recipes' back
    static void reset(FeelLanes& lanes, const FeelInstrument& instrument, std::size_t lane, std::size_t from,
                      std::size_t to)
    {
        for (FeelZone& zone : lanes.zones)
            if (zone.recipe.lane == lane)
            {
                for (std::size_t knot = std::max(from, zone.first); knot < std::min(to, zone.end()); ++knot)
                    zone.points[knot - zone.first].edit.reset();
                write(lanes, instrument.lanes()[lane], zone, from, to);
            }
    }

    // the recipes of `lane` forgotten over [from, to), its values kept
    static void bake(FeelLanes& lanes, std::size_t lane, std::size_t from, std::size_t to)
    {
        remove(lanes, lane, from, to);
    }

    // the zone of `lane` holding `knot`, if any
    static FeelZone* zone_at(FeelLanes& lanes, std::size_t lane, std::size_t knot)
    {
        for (FeelZone& zone : lanes.zones)
            if (zone.recipe.lane == lane && knot >= zone.first && knot < zone.end())
                return &zone;
        return nullptr;
    }

private:
    static bool within(double value, double low, double high) { return value >= low && value <= high; }

    static bool valid(const LaneRecipe& r)
    {
        return within(r.start, 0.0, 1.0) && within(r.end, 0.0, 1.0) && within(r.bend, -1.0, 1.0) &&
               within(r.variation, 0.0, 1.0) && within(r.smooth, 0.0, 1.0) && within(r.amount, 0.0, 1.0) &&
               std::isfinite(r.phase);
    }

    // a point's value: drawn by hand, or the recipe met with what lay under it
    static double value(const LaneSpec& spec, const LaneRecipe& recipe, const RecipePoint& point)
    {
        if (point.edit)
            return *point.edit;
        const double departure =
            recipe.mode == RecipeMode::replace ? point.raw - point.under : point.raw - spec.neutral;
        return std::clamp(point.under + recipe.amount * departure, spec.low, spec.high);
    }

    // the zone's knots within [from, to) written on its lane
    static void write(FeelLanes& lanes, const LaneSpec& spec, const FeelZone& zone, std::size_t from, std::size_t to)
    {
        std::vector<double>& knots = lanes.knots[zone.recipe.lane];
        for (std::size_t knot = std::max(from, zone.first); knot < std::min(to, zone.end()); ++knot)
            knots[knot] = value(spec, zone.recipe, zone.points[knot - zone.first]);
    }

    // the zones of `lane` cut away from [from, to): what lies on either side keeps its recipe
    static void remove(FeelLanes& lanes, std::size_t lane, std::size_t from, std::size_t to)
    {
        std::vector<FeelZone> kept;
        for (FeelZone& zone : lanes.zones)
        {
            if (zone.recipe.lane != lane || zone.end() <= from || zone.first >= to)
            {
                kept.push_back(std::move(zone));
                continue;
            }
            if (zone.first < from)
            {
                FeelZone before = zone;
                before.points.resize(from - zone.first);
                kept.push_back(std::move(before));
            }
            if (zone.end() > to)
            {
                zone.points.erase(zone.points.begin(),
                                  zone.points.begin() + static_cast<std::ptrdiff_t>(to - zone.first));
                zone.first = to;
                kept.push_back(std::move(zone));
            }
        }
        lanes.zones = std::move(kept);
    }
};
} // namespace grms::feel
