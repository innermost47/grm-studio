// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// Where the held and gated lanes of a part change (modules/feel/feel_curve.hpp): a held lane at each knot whose
// value differs from the one before, a gated lane where it falls silent or sounds again, looping with the part. Found
// once, off the audio thread, so that an instrument's player can ask, at any moment and without allocating, how long
// ago its state changed and how soon it will: what it needs to articulate an edge (an attack tongued in, the air
// stopped before a toot). A smooth lane has no edge.
#pragma once

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <limits>
#include <span>
#include <vector>

#include "models/feel/feel_lanes.hpp"
#include "models/feel/lane_spec.hpp"
#include "modules/feel/feel_curve.hpp"

namespace grms::feel
{
class FeelEdges
{
public:
    static constexpr double NEVER = std::numeric_limits<double>::infinity();

    FeelEdges() = default;

    FeelEdges(const FeelLanes& lanes, std::span<const LaneSpec> specs)
    {
        edges_.resize(specs.size());
        for (std::size_t lane = 0; lane < specs.size() && lane < lanes.knots.size(); ++lane)
        {
            const std::vector<double>& knots = lanes.knots[lane];
            length_ = static_cast<double>(knots.size());
            if (specs[lane].motion == LaneMotion::smooth)
                continue;
            for (std::size_t k = 0; k < knots.size(); ++k)
                if (state(specs[lane], knots[k]) != state(specs[lane], knots[(k + knots.size() - 1) % knots.size()]))
                    edges_[lane].push_back(static_cast<double>(k));
        }
    }

    // the knots of `lane` where it changes, in order
    std::span<const double> of(std::size_t lane) const { return edges_[lane]; }

    // knots since `lane` last changed, at or before `knot` (looped); NEVER if it never changes
    double since(std::size_t lane, double knot) const
    {
        const std::vector<double>& edges = edges_[lane];
        if (edges.empty())
            return NEVER;
        const double at = wrapped(knot);
        const auto next = std::upper_bound(edges.begin(), edges.end(), at);
        return next == edges.begin() ? at - (edges.back() - length_) : at - *(next - 1);
    }

    // knots until `lane` next changes, after `knot` (looped); NEVER if it never changes
    double until(std::size_t lane, double knot) const
    {
        const std::vector<double>& edges = edges_[lane];
        if (edges.empty())
            return NEVER;
        const double at = wrapped(knot);
        const auto next = std::upper_bound(edges.begin(), edges.end(), at);
        return next == edges.end() ? edges.front() + length_ - at : *next - at;
    }

private:
    // what an edge is a change of: a held lane's value, whether a gated lane sounds
    static double state(const LaneSpec& spec, double value)
    {
        return spec.motion == LaneMotion::gated ? (FeelCurve::silent(spec, value) ? 0.0 : 1.0) : value;
    }

    double wrapped(double knot) const
    {
        const double at = std::fmod(knot, length_);
        return at < 0.0 ? at + length_ : at;
    }

    std::vector<std::vector<double>> edges_;
    double length_ = 1.0;
};
} // namespace grms::feel
