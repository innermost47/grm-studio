// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// The place seen from outside, as a doll's house (ticket 36): the eyes round it, above it (dragged round and up or
// down, the wheel nearer or farther), the faces seen from inside drawn in the colour of what they absorb
// (app/room/material_tint.hpp), those between the eyes and the inside left as outlines; the floor's metre grid, the
// instruments where they stand with their shadows, the listener's head. A click on a face picks it.
#pragma once

#include <cstddef>
#include <functional>
#include <optional>
#include <vector>

#include <juce_gui_basics/juce_gui_basics.h>

#include "app/audio/studio_audio.hpp"
#include "app/room/hand_pan_figure.hpp"
#include "app/room/room_camera.hpp"
#include "models/pose.hpp"
#include "models/room_face.hpp"
#include "models/room_mesh.hpp"

namespace grms::ui
{
class PlaceView : public juce::Component
{
public:
    explicit PlaceView(StudioAudio& audio);

    // a face clicked
    std::function<void(RoomFace)> on_face;

    // the place read again from the session (its room, its instruments, the listener)
    void refresh();
    // the face picked, outlined (none: no face)
    void set_picked(std::optional<RoomFace> face);

    // the eyes as they stand now, and the face drawn under a point (the nearest), for the tests
    RoomCamera camera() const;
    std::optional<RoomFace> face_at(juce::Point<float> point) const;

    void paint(juce::Graphics& g) override;
    void mouseDown(const juce::MouseEvent& e) override;
    void mouseDrag(const juce::MouseEvent& e) override;
    void mouseUp(const juce::MouseEvent& e) override;
    void mouseWheelMove(const juce::MouseEvent& e, const juce::MouseWheelDetails& wheel) override;

private:
    // the faces seen from inside, the farthest first
    std::vector<std::size_t> seen(const RoomCamera& camera) const;

    StudioAudio& audio_;
    RoomMesh mesh_;
    Vector3 size_{};
    std::vector<HandPanFigure> figures_;
    std::vector<Pose> poses_;
    Pose listener_;
    std::optional<RoomFace> picked_;
    double azimuth_, elevation_, zoom_ = 1.0;
    double azimuth_at_press_ = 0.0, elevation_at_press_ = 0.0;
};
} // namespace grms::ui
