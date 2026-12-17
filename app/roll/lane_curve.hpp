// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// A Feel lane's curve drawn in a rectangle (modules/feel/feel_curve.hpp), its knots across the rectangle's width, its
// range up its height: smooth, held, or broken where a gated lane falls silent; its area filled from its zero. Drawn
// on the roll (app/roll/lane_painter.hpp) and on each profile's chip (app/roll/profile_chip.hpp).
#pragma once

#include <span>

#include <juce_graphics/juce_graphics.h>

#include "models/feel/lane_spec.hpp"

namespace grms::ui
{
class LaneCurve
{
public:
    // `knots` of a lane `spec` says, in `area`, its curve `stroke` px wide in `tint`
    static void paint(juce::Graphics& g, std::span<const double> knots, const feel::LaneSpec& spec,
                      juce::Rectangle<float> area, juce::Colour tint, float stroke);
    // where value `value` lies up `area`
    static float y_of(juce::Rectangle<float> area, const feel::LaneSpec& spec, double value);
};
} // namespace grms::ui
