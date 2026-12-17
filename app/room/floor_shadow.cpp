// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "app/room/floor_shadow.hpp"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <numbers>
#include <vector>

#include "app/room/convex_hull.hpp"
#include "constants/ui/colours.hpp"
#include "constants/ui/room_view.hpp"

namespace grms::ui
{
void FloorShadow::paint(juce::Graphics& g, const RoomCamera& camera, const Vector3& at, double radius)
{
    paint(g, camera, std::span<const Vector3>(&at, 1), std::span<const double>(&radius, 1));
}

std::vector<juce::Point<float>> FloorShadow::disc(const Vector3& at, double radius)
{
    std::vector<juce::Point<float>> points;
    for (int k = 0; k < room_view::CIRCLE_POINTS; ++k)
    {
        const double a = 2.0 * std::numbers::pi * k / room_view::CIRCLE_POINTS;
        points.emplace_back(static_cast<float>(at.x + radius * std::cos(a)),
                            static_cast<float>(at.y + radius * std::sin(a)));
    }
    return points;
}

juce::Path FloorShadow::drawn(const RoomCamera& camera, const std::vector<juce::Point<float>>& floor)
{
    std::vector<Vector3> corners;
    for (const juce::Point<float>& p : floor)
        corners.push_back({p.x, p.y, 0.0});
    return camera.polygon(corners);
}

void FloorShadow::paint(juce::Graphics& g, const RoomCamera& camera, std::span<const Vector3> axis,
                        std::span<const double> radii)
{
    // the layers, the widest first, laid one over another: their overlap darkest under the axis; within a layer each
    // stretch between two stations the hull of their discs on the floor (a band along the whole body), joined
    const std::size_t stations = std::min(axis.size(), radii.size());
    g.setColour(juce::Colour(colours::SHADOW).withAlpha(room_view::SHADOW_ALPHA / room_view::SHADOW_LAYERS));
    for (int layer = room_view::SHADOW_LAYERS - 1; layer >= 0; --layer)
    {
        const double share = static_cast<double>(layer) / std::max(1, room_view::SHADOW_LAYERS - 1);
        std::vector<std::vector<juce::Point<float>>> discs;
        for (std::size_t s = 0; s < stations; ++s)
            discs.push_back(disc(axis[s], radii[s] + share * room_view::SHADOW_PENUMBRA * std::max(0.0, axis[s].z)));
        juce::Path joined;
        if (discs.size() == 1)
            joined.addPath(drawn(camera, discs[0]));
        for (std::size_t s = 0; s + 1 < discs.size(); ++s)
        {
            std::vector<juce::Point<float>> both = discs[s];
            both.insert(both.end(), discs[s + 1].begin(), discs[s + 1].end());
            joined.addPath(drawn(camera, ConvexHull::corners(std::move(both))));
        }
        joined.setUsingNonZeroWinding(true);
        g.fillPath(joined);
    }
}
} // namespace grms::ui
