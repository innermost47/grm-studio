// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "app/roll/lane_curve.hpp"

#include <algorithm>
#include <cmath>

#include "constants/ui/feel_roll.hpp"
#include "modules/feel/feel_curve.hpp"

namespace grms::ui
{
float LaneCurve::y_of(juce::Rectangle<float> area, const feel::LaneSpec& spec, double value)
{
    const double share = spec.high > spec.low ? (value - spec.low) / (spec.high - spec.low) : 0.0;
    return area.getBottom() - static_cast<float>(std::clamp(share, 0.0, 1.0)) * area.getHeight();
}

void LaneCurve::paint(juce::Graphics& g, std::span<const double> knots, const feel::LaneSpec& spec,
                      juce::Rectangle<float> area, juce::Colour tint, float stroke)
{
    if (knots.empty() || area.getWidth() <= 0.0f)
        return;
    // a sample a pixel, broken where a gated lane falls silent; its area from its zero
    const float zero = y_of(area, spec, std::clamp(0.0, spec.low, spec.high));
    juce::Path curve, filled;
    bool drawing = false;
    float last = area.getX();
    const auto close = [&] {
        if (!drawing)
            return;
        filled.lineTo(last, zero);
        filled.closeSubPath();
        drawing = false;
    };
    const auto width = static_cast<int>(std::ceil(area.getWidth()));
    const double count = static_cast<double>(knots.size());
    for (int px = 0; px <= width; ++px)
    {
        const float x = area.getX() + static_cast<float>(px);
        const double knot = std::min(static_cast<double>(px) / area.getWidth() * count, count - 1e-9);
        const double value = feel::FeelCurve::at(knots, spec, knot);
        if (spec.motion == feel::LaneMotion::gated && feel::FeelCurve::silent(spec, value))
        {
            close();
            continue;
        }
        const float y = y_of(area, spec, value);
        if (!drawing)
        {
            curve.startNewSubPath(x, y);
            filled.startNewSubPath(x, zero);
            drawing = true;
        }
        else
            curve.lineTo(x, y);
        filled.lineTo(x, y);
        last = x;
    }
    close();
    g.setColour(tint.withAlpha(feel_roll::CURVE_FILL));
    g.fillPath(filled);
    g.setColour(tint);
    g.strokePath(curve, juce::PathStrokeType(stroke));
}
} // namespace grms::ui
