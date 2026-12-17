// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// The Feel lanes of a part as a whole (models/feel/feel_lanes.hpp): blank for an instrument's lanes, how long they
// last, made longer or shorter with the part (lengthened, they carry on what is written, as the part would loop it,
// the recipes' zones where they were; shortened, what lies past the end is cut, zones too), and whether lanes read
// from a file fit an instrument.
#pragma once

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <span>
#include <utility>
#include <vector>

#include "constants/feel.hpp"
#include "models/feel/feel_lanes.hpp"
#include "models/feel/lane_spec.hpp"
#include "modules/feel/feel_couplings.hpp"

namespace grms::feel
{
class FeelPart
{
public:
    // the knots in `beats` quarter notes, at least one
    static std::size_t knot_count(double beats)
    {
        return static_cast<std::size_t>(std::max(1L, std::lround(beats * KNOTS_PER_BEAT)));
    }

    static double beats(const FeelLanes& lanes)
    {
        return lanes.knots.empty() ? 0.0 : static_cast<double>(lanes.knots.front().size()) / KNOTS_PER_BEAT;
    }

    static FeelLanes blank(std::span<const LaneSpec> specs, double beats)
    {
        FeelLanes lanes;
        for (const LaneSpec& spec : specs)
            lanes.knots.emplace_back(knot_count(beats), spec.neutral);
        return lanes;
    }

    static FeelLanes resized(FeelLanes lanes, double beats)
    {
        const std::size_t count = knot_count(beats);
        for (std::vector<double>& lane : lanes.knots)
        {
            const std::size_t written = lane.size();
            lane.resize(count);
            for (std::size_t k = written; k < count; ++k)
                lane[k] = lane[k % written];
        }
        std::vector<FeelZone> kept;
        for (FeelZone& zone : lanes.zones)
            if (zone.first < count)
            {
                zone.points.resize(std::min(zone.points.size(), count - zone.first));
                kept.push_back(std::move(zone));
            }
        lanes.zones = std::move(kept);
        return lanes;
    }

    // one lane for each spec, all as long, every knot within its lane's values; each zone on a lane, within the part,
    // never over another of its lane, what was drawn by hand in it within the lane's values; no lane following itself
    static bool fits(const FeelLanes& lanes, std::span<const LaneSpec> specs)
    {
        if (!knots_fit(lanes, specs))
            return false;
        const std::size_t count = lanes.knots.front().size();
        std::vector<std::vector<bool>> taken(specs.size(), std::vector<bool>(count, false));
        for (const FeelZone& zone : lanes.zones)
        {
            if (zone.recipe.lane >= specs.size() || zone.points.empty() || zone.end() > count)
                return false;
            const LaneSpec& spec = specs[zone.recipe.lane];
            for (std::size_t knot = zone.first; knot < zone.end(); ++knot)
            {
                const RecipePoint& point = zone.points[knot - zone.first];
                if (taken[zone.recipe.lane][knot] || (point.edit && !within(*point.edit, spec)) ||
                    !std::isfinite(point.raw) || !std::isfinite(point.under))
                    return false;
                taken[zone.recipe.lane][knot] = true;
            }
        }
        return FeelCouplings::acyclic(lanes, specs.size());
    }

private:
    static bool within(double value, const LaneSpec& spec) { return value >= spec.low && value <= spec.high; }

    static bool knots_fit(const FeelLanes& lanes, std::span<const LaneSpec> specs)
    {
        if (lanes.knots.size() != specs.size() || lanes.knots.empty() || lanes.knots.front().empty())
            return false;
        for (std::size_t lane = 0; lane < specs.size(); ++lane)
        {
            if (lanes.knots[lane].size() != lanes.knots.front().size())
                return false;
            for (const double value : lanes.knots[lane])
                if (!within(value, specs[lane]))
                    return false;
        }
        return true;
    }
};
} // namespace grms::feel
