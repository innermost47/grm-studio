// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// The room seen from the listener (docs/architecture.md section 5): its walls and floor in perspective from their eyes
// (app/room/room_camera.hpp), the instruments standing in it, each lit by the level it really radiates (read every
// frame, VBlankAttachment). Dragging the room turns the head, and the sound turns with it; in the head's dial, the head
// faces the pointer at once, as fast as the hand moves, and a double click there brings the listener back to the place
// the studio starts them at (constants/session.hpp); dragging an instrument moves it; clicking a hand pan's field
// strikes it.
#pragma once

#include <cstddef>
#include <functional>
#include <optional>
#include <vector>

#include <juce_gui_basics/juce_gui_basics.h>

#include "app/audio/studio_audio.hpp"
#include "app/room/hand_pan_figure.hpp"
#include "app/room/touch_marks.hpp"
#include "app/room/room_camera.hpp"
#include "models/pose.hpp"
#include "models/vector3.hpp"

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
    // called when an instrument is double-clicked: to dive into it
    std::function<void(std::size_t)> on_open;
    // called at each frame the view glides into or out of an instrument: how deep it is (0 the listener's eyes, 1
    // the player's place)
    std::function<void(double)> on_depth;

    // the view glides to instrument `instrument`'s player's place, or back to the listener's eyes (the listener does
    // not move: what is heard stays where it is heard)
    void dive(std::size_t instrument);
    void surface();
    double depth() const { return depth_; }

    // a frame of the display at `seconds` (VBlankAttachment; also for a view drawn without a display): each
    // instrument's glow follows the level it radiated, the notes its player played show on it
    void advance(double seconds);

    void paint(juce::Graphics& g) override;
    void mouseDown(const juce::MouseEvent& event) override;
    void mouseDrag(const juce::MouseEvent& event) override;
    void mouseUp(const juce::MouseEvent& event) override;
    void mouseDoubleClick(const juce::MouseEvent& event) override;

    // the head's dial, bottom right
    juce::Rectangle<float> dial() const;

private:
    enum class Drag
    {
        none,
        turning,
        aiming, // in the head's dial
        moving,  // an instrument's player, with their stand
        raising, // an instrument on its stand, shift held
    };

    RoomCamera camera() const;
    // where the eyes are: the listener's, gliding to the player's of the instrument dived into
    Pose eyes() const;
    // the depth one frame later, `elapsed` seconds on
    void glide(double elapsed);
    // what the players' hands did since the last frame, `elapsed` seconds ago
    void take_touches(StudioSession& session, double elapsed);
    void paint_room(juce::Graphics& g, const RoomCamera& camera) const;
    void paint_labels(juce::Graphics& g, const RoomCamera& camera) const;
    void paint_head(juce::Graphics& g) const;
    bool on_dial(juce::Point<float> point) const;
    // the head turned to face `pointer`, seen from above in the dial
    void aim(juce::Point<float> pointer);
    // the listener moved: the scene follows, the panels are told
    void listener_moved();
    void paint_hint(juce::Graphics& g, const juce::String& text) const;

    StudioAudio& audio_;
    Pose listener_;                    // as drawn: it turns at once, the scene follows
    std::vector<Pose> poses_;          // each instrument's, by hand pan of the project (drawn or not)
    std::vector<HandPanFigure> figures_; // the instruments played (each says which it is)
    std::vector<float> glow_db_;       // each instrument's level as lit, falling back after a strike
    TouchMarks marks_;                 // the notes played, as the instruments show them
    double last_frame_ = 0.0;
    std::size_t dived_ = 0;           // the instrument dived into, or last dived into
    double depth_ = 0.0, deep_ = 0.0; // how deep the view is, and how deep it glides to (0 or 1)

    Drag drag_ = Drag::none;
    std::optional<std::size_t> pressed_; // the figure under the press
    double yaw_at_press_ = 0.0;
    Pose player_at_press_;               // where the pressed instrument's player stood
    double height_at_press_ = 0.0;       // how high the pressed instrument stood
    std::optional<Vector3> floor_at_press_; // the point pressed, at the pressed instrument's height

    juce::VBlankAttachment frames_;
};
} // namespace grms::ui
