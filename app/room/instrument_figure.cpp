// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "app/room/instrument_figure.hpp"

#include <cmath>
#include <numbers>

#include "constants/ui/colours.hpp"
#include "constants/ui/room_view.hpp"
#include "constants/ui/sizes.hpp"

namespace grms::ui
{
juce::Path InstrumentFigure::circle(const RoomCamera& camera, const Vector3& centre, double radius)
{
    juce::Path path;
    for (int k = 0; k <= room_view::CIRCLE_POINTS; ++k)
    {
        const double a = 2.0 * std::numbers::pi * k / room_view::CIRCLE_POINTS;
        const std::optional<juce::Point<float>> p =
            camera.project({centre.x + radius * std::cos(a), centre.y + radius * std::sin(a), centre.z});
        if (!p)
            return {};
        if (k == 0)
            path.startNewSubPath(*p);
        else
            path.lineTo(*p);
    }
    path.closeSubPath();
    return path;
}

void InstrumentFigure::paint_rings_round(juce::Graphics& g, const RoomCamera& camera, const Vector3& centre,
                                         double radius, float glow) const
{
    const juce::Colour accent = tint();
    for (int r = room_view::RINGS; r >= 1; --r)
    {
        const juce::Path ring = circle(camera, centre, radius + r * room_view::RING_SPACING);
        const float fade = 1.0f - static_cast<float>(r - 1) / room_view::RINGS;
        g.setColour(accent.withAlpha(glow * fade));
        g.strokePath(ring, juce::PathStrokeType(borders::RING));
    }
}

bool InstrumentFigure::within_rings(juce::Point<float> point, const RoomCamera& camera, const Vector3& centre,
                                    double radius)
{
    return circle(camera, centre, radius + room_view::RINGS * room_view::RING_SPACING).contains(point);
}

juce::Colour InstrumentFigure::body(float glow) const
{
    return juce::Colour(colours::RAISED)
        .overlaidWith(tint().withAlpha(room_view::SHELL_TINT + room_view::SHELL_GLOW * glow));
}
} // namespace grms::ui
