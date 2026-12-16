// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// The pinhole the room is seen through (constants/ui/room_view.hpp): at the listener's eyes, turned as their head
// turns about the vertical (the view stays level), its horizon lifted on the screen; or anywhere, raised or lowered
// (a place seen from outside, app/widgets/place_view.hpp), its field and the screen's height of straight ahead given.
// Room points to the screen, segments and flat polygons cut where they pass behind the eyes, and a point of the screen
// back onto a level plane of the room.
#pragma once

#include <optional>
#include <vector>

#include <juce_graphics/juce_graphics.h>

#include "models/pose.hpp"
#include "models/vector3.hpp"

namespace grms::ui
{
class RoomCamera
{
public:
    // the listener's eyes and `bounds`, the view on the screen
    RoomCamera(const Pose& listener, juce::Rectangle<float> bounds);
    // the eyes at `eyes` (its yaw and pitch: raising the front looks up), `field_of_view` across `bounds` (degrees),
    // straight ahead drawn at `horizon` of their height from the top
    RoomCamera(const Pose& eyes, juce::Rectangle<float> bounds, double field_of_view, double horizon);

    // where a room point is drawn, if it is in front of the eyes
    std::optional<juce::Point<float>> project(const Vector3& point) const;

    // a room segment as drawn, its part behind the eyes cut away (none when it is all behind)
    std::optional<juce::Line<float>> project(const Vector3& from, const Vector3& to) const;

    // a flat convex room polygon as drawn (its corners in order), its part behind the eyes cut away (empty when it
    // is all behind)
    juce::Path polygon(const std::vector<Vector3>& corners) const;

    // the room point under a point of the screen, on the level plane at `height` (m), if the eyes see that plane there
    std::optional<Vector3> on_plane(juce::Point<float> screen, double height) const;

    // pixels per metre at a room point's depth (to size what is drawn there)
    float scale_at(const Vector3& point) const;

    // where the eyes are, in the room
    const Vector3& eyes() const { return eyes_; }

private:
    // a room point in the eyes' axes: x ahead, y to the left, z up
    Vector3 local(const Vector3& point) const;
    juce::Point<float> screen(const Vector3& local) const;

    Vector3 eyes_;
    double cos_yaw_, sin_yaw_, cos_pitch_, sin_pitch_;
    double focal_;            // px
    juce::Point<float> centre_; // where straight ahead is drawn
};
} // namespace grms::ui
