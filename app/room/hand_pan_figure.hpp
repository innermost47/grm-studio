// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// A hand pan as the room view draws it (app/widgets/room_view.hpp): its shell's rim, its fields where they radiate
// from (instruments/handpan/shell_layout.hpp), each as large as its plate, and rings around it lit by the level it
// radiates. Which field lies under a point of the screen, to strike it.
#pragma once

#include <optional>
#include <vector>

#include <juce_graphics/juce_graphics.h>

#include "app/room/room_camera.hpp"
#include "models/handpan/sound_model.hpp"
#include "models/pose.hpp"
#include "models/vector3.hpp"

namespace grms::ui
{
class HandPanFigure
{
public:
    // `sound` standing at `pose`
    HandPanFigure(const handpan::SoundModel& sound, const Pose& pose);

    // drawn through `camera`, its rings lit by `glow` (0 silent, 1 loud)
    void paint(juce::Graphics& g, const RoomCamera& camera, float glow) const;

    // the note of the field drawn under `point`, the nearest to the eyes first
    std::optional<int> field_under(juce::Point<float> point, const RoomCamera& camera) const;

    // whether `point` falls on the instrument or its rings (to pick it up)
    bool under(juce::Point<float> point, const RoomCamera& camera) const;

    // the top of the instrument in the room, where its label hangs
    Vector3 top() const;

private:
    // a level circle of the room as drawn, if it is in front of the eyes
    static juce::Path circle(const RoomCamera& camera, const Vector3& centre, double radius);

    Pose pose_;
    std::vector<Vector3> centres_; // each field's, in the room
    std::vector<double> radii_;    // each field's plate, m
    std::vector<int> notes_;
};
} // namespace grms::ui
