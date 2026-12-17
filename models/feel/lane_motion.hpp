// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// How a Feel lane moves from one knot to the next (modules/feel/feel_curve.hpp).
#pragma once

namespace grms::feel
{
enum class LaneMotion
{
    smooth, // a curve through the knots, never beyond two neighbours (how far the tongue is, how hard one blows)
    held,   // each knot held until the next (a toot or not, breathing in or not)
    gated   // smooth while away from the lane's lowest value, which is silence: into it and out of it at once, at a
            // knot (the breath stopped, the breath let through: the player articulates the edge)
};
} // namespace grms::feel
