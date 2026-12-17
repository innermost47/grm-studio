// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// The place seen from outside, as a doll's house (ticket 36): the eyes round it, above it (dragged round and up or
// down, the wheel nearer or farther), the faces seen from inside drawn in the colour of what they absorb
// (app/room/material_tint.hpp), those between the eyes and the inside left as outlines; the floor's metre grid, the
// instruments where they stand with their shadows, the listener's head. A click on a face picks it. A handle on each
// wall and the ceiling, always drawn: dragged, the face moves out or in by the steps of the room's measures
// (app/room/room_steps.hpp), its measure told, what is inside left where it stands (session/room/room_editor.hpp),
// one step of the history; the eyes keep their framing until it is let go. The listener's head dragged across the
// floor, kept inside the room.
#pragma once

#include <cstddef>
#include <functional>
#include <memory>
#include <optional>
#include <vector>

#include <juce_gui_basics/juce_gui_basics.h>

#include "app/audio/studio_audio.hpp"
#include "app/room/instrument_figure.hpp"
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

    // a face clicked, or its handle grabbed
    std::function<void(RoomFace)> on_face;
    // the room changed by a handle, or the listener moved
    std::function<void()> on_room;

    // the place read again from the session (its room, its instruments, the listener)
    void refresh();
    // the face picked, outlined (none: no face)
    void set_picked(std::optional<RoomFace> face);

    // the eyes as they stand now, and the face drawn under a point (the nearest), for the tests
    RoomCamera camera() const;
    std::optional<RoomFace> face_at(juce::Point<float> point) const;
    // where a face's handle is drawn (none for the floor, or behind the eyes), the handle under a point
    std::optional<juce::Point<float>> handle_point(RoomFace face) const;
    std::optional<RoomFace> handle_at(juce::Point<float> point) const;
    // where the listener's head is drawn, and whether a point grabs it
    std::optional<juce::Point<float>> listener_point() const;
    bool on_listener(juce::Point<float> point) const;

    void paint(juce::Graphics& g) override;
    void mouseMove(const juce::MouseEvent& e) override;
    void mouseExit(const juce::MouseEvent& e) override;
    void mouseDown(const juce::MouseEvent& e) override;
    void mouseDrag(const juce::MouseEvent& e) override;
    void mouseUp(const juce::MouseEvent& e) override;
    void mouseWheelMove(const juce::MouseEvent& e, const juce::MouseWheelDetails& wheel) override;

private:
    // the faces seen from inside, the farthest first
    std::vector<std::size_t> seen(const RoomCamera& camera) const;
    std::optional<juce::Point<float>> handle_point(const RoomCamera& camera, RoomFace face) const;
    void paint_handles(juce::Graphics& g, const RoomCamera& camera) const;

    StudioAudio& audio_;
    RoomMesh mesh_;
    Vector3 size_{};
    Vector3 framed_{}; // the size the eyes frame: the room's, held while a handle is dragged
    std::vector<std::unique_ptr<InstrumentFigure>> figures_;
    Pose listener_;
    std::optional<RoomFace> picked_;
    double azimuth_, elevation_, zoom_ = 1.0;
    double azimuth_at_press_ = 0.0, elevation_at_press_ = 0.0;
    std::optional<RoomFace> hovered_, dragged_; // the handle under the mouse, the one dragged
    double length_at_press_ = 0.0;              // m: the measure across the face dragged, at the press
    juce::Point<float> per_metre_;              // px: the screen's way out of the face dragged, for a metre
    bool listener_hovered_ = false, moving_listener_ = false;
};
} // namespace grms::ui
