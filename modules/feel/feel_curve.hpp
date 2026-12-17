// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// The value of a Feel lane between its knots, looping with the part (models/feel/lane_motion.hpp): smooth, the
// monotone cubic through the knots (kit/monotone_cubic.hpp: no overshoot, no corner, the last knot joining the
// first); held, each knot until the next; gated, smooth while it sounds, and silence entered or left at a knot, at
// once (a knot of silence holds the one before it, and is never a neighbour the curve bends towards).
#pragma once

#include <cmath>
#include <cstddef>
#include <span>

#include "kit/monotone_cubic.hpp"
#include "models/feel/lane_spec.hpp"

namespace grms::feel
{
class FeelCurve
{
public:
    // `knot`: the position along the part in knots (any: it loops)
    static double at(std::span<const double> knots, const LaneSpec& spec, double knot)
    {
        switch (spec.motion)
        {
        case LaneMotion::smooth:
            return MonotoneCubic::periodic(knots, knot);
        case LaneMotion::held:
            return looped(knots, static_cast<long long>(std::floor(knot)));
        case LaneMotion::gated:
            break;
        }
        const double floor = std::floor(knot);
        const auto i = static_cast<long long>(floor);
        const double y0 = looped(knots, i), y1 = looped(knots, i + 1);
        if (silent(spec, y0) || silent(spec, y1))
            return y0;
        const double before = looped(knots, i - 1), after = looped(knots, i + 2);
        return MonotoneCubic::between(silent(spec, before) ? y0 : before, y0, y1, silent(spec, after) ? y1 : after,
                                      knot - floor);
    }

    // a gated lane at its lowest value: silence
    static bool silent(const LaneSpec& spec, double value) { return value <= spec.low; }

    static double looped(std::span<const double> knots, long long k)
    {
        const auto n = static_cast<long long>(knots.size());
        return knots[static_cast<std::size_t>(((k % n) + n) % n)];
    }
};
} // namespace grms::feel
