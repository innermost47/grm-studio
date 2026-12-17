// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "app/room/floor_shadow.hpp"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <numbers>
#include <vector>

#include "constants/ui/colours.hpp"
#include "constants/ui/room_view.hpp"

namespace grms::ui
{
void FloorShadow::paint(juce::Graphics& g, const RoomCamera& camera, const Vector3& at, double radius)
{
    paint(g, camera, std::span<const Vector3>(&at, 1), std::span<const double>(&radius, 1));
}

void FloorShadow::paint(juce::Graphics& g, const RoomCamera& camera, std::span<const Vector3> axis,
                        std::span<const double> radii)
{
    // the layers, the widest first, laid one over another: their overlap darkest under the axis; within a layer the
    // stations' discs joined (filled once where they overlap)
    g.setColour(juce::Colour(colours::SHADOW).withAlpha(room_view::SHADOW_ALPHA / room_view::SHADOW_LAYERS));
    for (int layer = room_view::SHADOW_LAYERS - 1; layer >= 0; --layer)
    {
        juce::Path joined;
        for (std::size_t s = 0; s < axis.size() && s < radii.size(); ++s)
        {
            const Vector3& at = axis[s];
            const double widest = room_view::SHADOW_SPREAD * std::max(0.0, at.z);
            const double r = radii[s] * (1.0 + widest * layer / std::max(1, room_view::SHADOW_LAYERS - 1));
            std::vector<Vector3> disc;
            for (int k = 0; k < room_view::CIRCLE_POINTS; ++k)
            {
                const double a = 2.0 * std::numbers::pi * k / room_view::CIRCLE_POINTS;
                disc.push_back({at.x + r * std::cos(a), at.y + r * std::sin(a), 0.0});
            }
            joined.addPath(camera.polygon(disc));
        }
        joined.setUsingNonZeroWinding(true);
        g.fillPath(joined);
    }
}
} // namespace grms::ui
