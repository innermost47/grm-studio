// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// The shapes every instrument offers on every lane (models/feel/lane_shape.hpp), from GRM Guitar's gesture shapes:
//   Flat          the recipe's end throughout;
//   Rise, Fall    from its start to its end, or back;
//   Swell, Dip    up to its end halfway and back, or down;
//   Meter         the bar's own accents, each level of the bar weighted;
//   Beats         on at each beat (for PULSE_LENGTH of it), off between;
//   Offbeats      on halfway between the beats;
//   Bars          on at each bar's first beat;
//   Wave          once up and down over each bar;
//   Drift         wandering slowly, never repeating;
//   Random beats  a level drawn for each quarter note, by its place (the same quarter, the same level).
#pragma once

#include <array>
#include <cmath>
#include <cstdint>
#include <numbers>
#include <span>

#include "constants/feel.hpp"
#include "models/feel/lane_shape.hpp"
#include "modules/feel/feel_motion.hpp"

namespace grms::feel
{
class CommonShapes
{
public:
    static std::span<const LaneShape> all()
    {
        static constexpr std::array<LaneShape, 12> shapes{{
            {"Flat", [](const ShapeContext&) { return 1.0; }},
            {"Rise", [](const ShapeContext& c) { return c.x; }},
            {"Fall", [](const ShapeContext& c) { return 1.0 - c.x; }},
            {"Swell", [](const ShapeContext& c) { return 4.0 * c.x * (1.0 - c.x); }},
            {"Dip", [](const ShapeContext& c) { return 1.0 - 4.0 * c.x * (1.0 - c.x); }},
            {"Meter", [](const ShapeContext& c) { return METER_WEIGHTS[c.level]; }},
            {"Beats", [](const ShapeContext& c) { return in_beat(c) < PULSE_LENGTH ? 1.0 : 0.0; }},
            {"Offbeats",
             [](const ShapeContext& c) { return in_beat(c) >= 0.5 && in_beat(c) < 0.5 + PULSE_LENGTH ? 1.0 : 0.0; }},
            {"Bars", [](const ShapeContext& c) { return c.in_bar < PULSE_LENGTH ? 1.0 : 0.0; }},
            {"Wave",
             [](const ShapeContext& c) {
                 return 0.5 - 0.5 * std::cos(2.0 * std::numbers::pi * c.in_bar / c.beats_per_bar);
             }},
            {"Drift", [](const ShapeContext& c) { return 0.5 + 0.5 * FeelMotion::at(MOTION_SMOOTH * c.beat); }},
            {"Random beats",
             [](const ShapeContext& c) {
                 return c.dice->uniform(RANDOM_BEATS, static_cast<std::int64_t>(std::floor(c.beat)));
             }},
        }};
        return shapes;
    }

    // a shape's place in its beat, 0 to 1
    static double in_beat(const ShapeContext& c) { return c.in_bar - std::floor(c.in_bar); }

private:
    static constexpr std::uint32_t RANDOM_BEATS = 1; // the dice's purpose
};
} // namespace grms::feel
