// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// A hand pan as the room view draws it (app/widgets/room_view.hpp): its shell's dome, its fields as they lie on it
// (instruments/handpan/field_outlines.hpp: ellipses as large as their outlines, their dimples), drawn from the
// farthest to the nearest, those facing away from the eyes hidden; rings around it lit by the level it radiates. On
// each field, the notes played on it (app/room/touch_marks.hpp): a strike where its hand struck, how hard, a finger
// laid. Which field lies under a point of the screen, to strike it.
#pragma once

#include <cstddef>
#include <optional>
#include <vector>

#include <juce_graphics/juce_graphics.h>

#include "app/room/room_camera.hpp"
#include "app/room/touch_marks.hpp"
#include "models/handpan/field_outline.hpp"
#include "models/handpan/sound_model.hpp"
#include "models/pose.hpp"
#include "models/touch_point.hpp"
#include "models/vector3.hpp"
#include "scene/geometry/frame.hpp"

namespace grms::ui
{
class HandPanFigure
{
public:
    // `sound` standing at `pose`, the graph's voice `instrument`
    HandPanFigure(const handpan::SoundModel& sound, const Pose& pose, std::size_t instrument);

    // its rings drawn through `camera`, lit by `glow` (0 silent, 1 loud): under every instrument, so drawn before
    // any of them (Anthony, 16/12/2026)
    void paint_rings(juce::Graphics& g, const RoomCamera& camera, float glow) const;
    // the instrument drawn through `camera`, its shell tinted by `glow`, the notes `marks` shows on it
    void paint(juce::Graphics& g, const RoomCamera& camera, float glow, const TouchMarks& marks) const;

    // the note of the field drawn under `point`, the nearest to the eyes first
    std::optional<int> field_under(juce::Point<float> point, const RoomCamera& camera) const;

    // whether `point` falls on the instrument or its rings (to pick it up)
    bool under(juce::Point<float> point, const RoomCamera& camera) const;

    // the top of the instrument in the room, where its label hangs
    Vector3 top() const;

    std::size_t instrument() const { return instrument_; }

private:
    // a level circle of the room as drawn, if it is in front of the eyes
    static juce::Path circle(const RoomCamera& camera, const Vector3& centre, double radius);
    // an ellipse on a field's shell as drawn: about (along, across) from its centre (m), its half axes along and
    // across; none when a point of it is behind the eyes
    juce::Path patch(const RoomCamera& camera, const handpan::FieldOutline& field, double along, double across,
                     double half_along, double half_across) const;
    // a point of a field's shell as drawn, (along, across) from its centre (m), if it is in front of the eyes
    std::optional<juce::Point<float>> shown(const RoomCamera& camera, const handpan::FieldOutline& field, double along,
                                            double across) const;
    // a straight line between two touch points of a field as drawn (none behind the eyes)
    juce::Path segment(const RoomCamera& camera, const handpan::FieldOutline& field, TouchPoint from,
                       TouchPoint to) const;
    // the fields the eyes see, the farthest first
    std::vector<std::size_t> seen(const RoomCamera& camera) const;
    // level slice `k` of the dome (0 the rim, DOME_SLICES - 1 just under the ding), seen through `camera`
    juce::Path dome_slice(const RoomCamera& camera, int k) const;
    void paint_field(juce::Graphics& g, const RoomCamera& camera, const handpan::FieldOutline& field) const;
    void paint_marks(juce::Graphics& g, const RoomCamera& camera, const handpan::FieldOutline& field,
                     const TouchMarks& marks) const;

    Pose pose_;
    Frame frame_;
    std::size_t instrument_;
    std::vector<handpan::FieldOutline> fields_; // in the instrument's axes
};
} // namespace grms::ui
