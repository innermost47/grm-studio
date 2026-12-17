// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// An instrument's shadow on the floor (Anthony, 16/12/2026: to see where it stands), under a light straight above
// (constants/ui/room_view.hpp): as wide as the instrument, darkest under its axis, blurred the more the higher it
// stands, as a penumbra widens with the distance to what it falls on, whatever the size of what casts it (Anthony,
// 17/12/2026: a thin tube's shadow as blurred as a hand pan's at its height; sharp where it touches the floor). A long
// body (a didgeridoo's tube) casts one band along its axis, each stretch between two stations the hull of their
// shadows: blurred as high as it stands there.
#pragma once

#include <span>
#include <vector>

#include <juce_graphics/juce_graphics.h>

#include "app/room/room_camera.hpp"
#include "models/vector3.hpp"

namespace grms::ui
{
class FloorShadow
{
public:
    // the shadow of what stands at `at` (its axis, `at.z` above the floor), `radius` (m) from its axis to its edge
    static void paint(juce::Graphics& g, const RoomCamera& camera, const Vector3& at, double radius);
    // the shadow of a body along `axis`, `radii` (m) from its axis to its edge at each of its stations
    static void paint(juce::Graphics& g, const RoomCamera& camera, std::span<const Vector3> axis,
                      std::span<const double> radii);

private:
    // a disc of the floor (its points in metres, x and y), and a convex polygon of the floor as drawn
    static std::vector<juce::Point<float>> disc(const Vector3& at, double radius);
    static juce::Path drawn(const RoomCamera& camera, const std::vector<juce::Point<float>>& floor);
};
} // namespace grms::ui
