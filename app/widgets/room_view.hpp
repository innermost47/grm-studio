// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// The room seen from the listener (docs/architecture.md section 5): its walls and floor in perspective from their eyes
// (app/room/room_camera.hpp), the instruments standing in it, each lit by the level it really radiates (read every
// frame, VBlankAttachment). Dragging the room turns the head, and the sound turns with it; in the head's dial, the head
// faces the pointer at once, as fast as the hand moves; dragging an instrument moves it; clicking a hand pan's field
// strikes it.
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

namespace grms::ui
{
class RoomView : public juce::Component
{
public:
    explicit RoomView(StudioAudio& audio);

    // the session opened, or changed outside the view: what is drawn read again
    void refresh();

    // called when the view moved the listener or an instrument
    std::function<void()> on_moved;

    // a frame of the display at `seconds` (VBlankAttachment; also for a view drawn without a display): each
    // instrument's glow follows the level it radiated
    void advance(double seconds);

    void paint(juce::Graphics& g) override;
    void mouseDown(const juce::MouseEvent& event) override;
    void mouseDrag(const juce::MouseEvent& event) override;
    void mouseUp(const juce::MouseEvent& event) override;

private:
    enum class Drag
    {
        none,
        turning,
        aiming, // in the head's dial
        moving,
    };

    RoomCamera camera() const;
    void paint_room(juce::Graphics& g, const RoomCamera& camera) const;
    void paint_labels(juce::Graphics& g, const RoomCamera& camera) const;
    void paint_head(juce::Graphics& g) const;
    // the head's dial, bottom right
    juce::Rectangle<float> dial() const;
    // the head turned to face `pointer`, seen from above in the dial
    void aim(juce::Point<float> pointer);
    // the listener moved: the scene follows, the panels are told
    void listener_moved();
    void paint_hint(juce::Graphics& g, const juce::String& text) const;

    StudioAudio& audio_;
    Pose listener_;                    // as drawn: it turns at once, the scene follows
    std::vector<Pose> poses_;          // each instrument's
    std::vector<HandPanFigure> figures_;
    std::vector<float> glow_db_;       // each instrument's level as lit, falling back after a strike
    double last_frame_ = 0.0;

    Drag drag_ = Drag::none;
    std::optional<std::size_t> pressed_; // the instrument under the press
    double yaw_at_press_ = 0.0;

    juce::VBlankAttachment frames_;
};
} // namespace grms::ui
