// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// The hand pan roll (GRM Hand Pan v0.2.3's SequencerView, ticket 14): a part of a hand pan of the session composed
// one line a step, read from the bottom (played first) up, a bar on screen (app/roll/roll_painter.hpp). Each change is
// made to the session's parts at once (heard from the next block, the cards' miniatures with it); the hands each hit
// is struck with are its player's (instruments/handpan/part_rehearsal.hpp, rehearsed again at each change, of the part,
// the tempo, the player or the place). The wheel scrolls through the bars, a bar a gesture however hard (a touchpad's
// swipe, a wheel spun in one go, each notch turned slowly: app/roll/wheel_gestures.hpp); while playing the view
// follows the playhead. What moves is refreshed at the screen's rhythm (VBlankAttachment). Under the part, faint,
// what the others play in the card (app/roll/ghost_painter.hpp), a note the hand pan does not have in a gap of its own
// at its just place among the fields (app/roll/ghost_layout.hpp).
//
// Drawing (Anthony, 26/11/2026, 01/12/2026): a click on a field puts a hit there, a drag up or down sets how loud; a
// hit taken by its body moves the selection (onto a sweet spot it comes close to), by its rim a drag up or down makes
// the selection louder or softer (the cursor tells which); each field shows its sweet spots 'D', 'O' and 'P' (named by
// a tooltip); Ctrl + drag from elsewhere draws a selection rectangle, Ctrl + click on a hit adds it to the selection
// or takes it out; a double-click removes a hit; a right click chooses the hand, and what the hit does: a strike, a
// muted strike or a harmonic. A step takes two hands at most (a harmonic both). A hit drawn while the transport is
// still is heard. A click on the gutter of the bars' numbers selects the bar whole, Ctrl + click adds another. The
// shortcuts: Ctrl + A (the bar on screen), C, X, V, D (clone), Z, Shift + Z or Y, Delete, Escape (the selection, or
// out of the roll).
#pragma once

#include <cstddef>
#include <functional>
#include <optional>
#include <string>
#include <vector>

#include <juce_gui_basics/juce_gui_basics.h>

#include "app/audio/studio_audio.hpp"
#include "app/roll/roll_edits.hpp"
#include "app/roll/roll_geometry.hpp"
#include "app/roll/wheel_gestures.hpp"
#include "models/ghost_note.hpp"
#include "models/hand.hpp"
#include "models/handpan/pattern.hpp"
#include "models/player_hands.hpp"
#include "models/pose.hpp"
#include "models/touch_point.hpp"
#include "models/ui/roll_point.hpp"

namespace grms::ui
{
class HandPanRoll : public juce::Component, public juce::TooltipClient
{
public:
    explicit HandPanRoll(StudioAudio& audio);

    // hand pan `instrument`'s part `part` composed (another one: nothing selected)
    void show(std::size_t instrument, int part);
    std::size_t instrument() const { return instrument_; }
    int part() const { return part_; }

    // what the others play in the card composed, shown under the part (the gaps laid out again when it changes)
    void set_ghosts(std::vector<GhostNote> ghosts);
    const std::vector<GhostNote>& ghosts() const { return ghosts_; }
    // the columns of the notes the hand pan does not have, and where a gap's circle is on a step's line (tests)
    const std::vector<int>& gaps() const { return gaps_; }

    // called after each change the roll makes to the part
    std::function<void()> on_changed;
    // called when Escape is pressed with nothing selected
    std::function<void()> on_leave;

    // a frame of the display at `seconds` (VBlankAttachment; also for a roll drawn without a display): the part read
    // again if it changed, the glide, the playhead, the lights
    void advance(double seconds);

    // `bars` bars up (later) or down from the bar last asked for, within the part: the roll glides there
    void scroll_bars(int bars);

    // the commands (the toolbar's and the shortcuts)
    void select_bar(int bar, bool add);
    void select_all();
    void copy();
    void cut();
    void paste();
    void clone();
    void clear();
    void remove_selection();
    // any other change to the part (its bars, its signature), one step of the studio's history
    void change(const std::function<void(handpan::Pattern&)>& edit);

    // for tests and tools: the step at the bottom line, the one it glides to, the selection, a hit's light, the hand
    // of each hit, where a field's circle, a hit and its rim, and a step's line in the bars' gutter are in the view
    double bottom_step() const { return bottom_; }
    double target_step() const { return target_; }
    const std::vector<int>& selection() const { return edits_.selection(); }
    float glow(std::size_t hit) const { return hit < glow_.size() ? glow_[hit] : 0.0f; }
    const std::vector<std::optional<Hand>>& hands() const { return hands_; }
    juce::Point<float> field_point(int step, int field) const;
    juce::Point<float> hit_point(int hit) const;
    juce::Point<float> hit_rim_point(int hit) const;
    juce::Point<float> gutter_point(int step) const;

    void paint(juce::Graphics& g) override;
    void resized() override;
    void mouseMove(const juce::MouseEvent& e) override;
    void mouseDown(const juce::MouseEvent& e) override;
    void mouseDrag(const juce::MouseEvent& e) override;
    void mouseUp(const juce::MouseEvent& e) override;
    void mouseDoubleClick(const juce::MouseEvent& e) override;
    void mouseWheelMove(const juce::MouseEvent& e, const juce::MouseWheelDetails& wheel) override;
    bool keyPressed(const juce::KeyPress& key) override;
    juce::String getTooltip() override; // the sweet spot under the mouse

private:
    enum class Drag
    {
        none,
        size,
        move,
        rectangle
    };

    const handpan::Pattern& pattern() const; // the part's, or an empty one
    void reload();                           // the part, the tempo, the player or the place changed
    bool stale() const;                      // whether they changed since last read
    void apply(const handpan::Pattern& pattern); // to the session (each change a step of its history)
    void gesture(bool begins);                   // a press begins a gesture, its release ends it: one step
    void scroll_to(double bottom);
    int shown_bar() const;
    int playing_step() const; // -1: none
    RollGeometry geometry() const;
    void light_step(int step);
    bool fade(double seconds); // true while something still glows

    RollPoint roll_point(juce::Point<float> view) const;
    int hit_under(RollPoint point) const; // -1: none
    bool field_under(RollPoint point, int& step, int& field) const;
    int column_of(int field) const;
    int bar_under(float y) const;
    bool on_rim(int hit, RollPoint point) const;
    void add_hit(RollPoint point, int step, int field);
    void drag_move(RollPoint point);
    void hear(const handpan::PatternHit& hit);
    void show_hit_menu();

    StudioAudio& audio_;
    std::size_t instrument_ = 0;
    int part_ = -1;
    juce::Rectangle<int> roll_area_, left_gutter_, right_gutter_, names_area_;

    // what was read last: the part, the tempo, the player's hands, the place
    handpan::Pattern shown_;
    double shown_tempo_ = 0.0;
    PlayerHands shown_player_;
    Pose shown_pose_;
    std::vector<int> columns_;                 // each field's column
    std::vector<GhostNote> ghosts_;            // what the others play
    std::vector<int> pitches_;                 // the fields' notes, then the gaps'
    std::vector<int> gaps_;                    // each gap's column
    std::vector<std::string> names_;           // each field's note
    std::vector<std::optional<Hand>> hands_;   // each hit's hand (none: refused)
    std::vector<float> glow_;                  // each hit's light

    double bottom_ = 0.0, target_ = 0.0; // the step at the bottom line, gliding to the first step of the bar asked for
    WheelGestures wheel_;
    int shown_step_ = -1; // the step playing, as last drawn
    double last_frame_ = -1.0;
    std::optional<int> heard_note_; // a finger a hit heard has laid, lifted when its length is over
    double heard_until_ = 0.0;

    RollEdits edits_;
    Drag drag_ = Drag::none;
    handpan::Pattern drag_base_; // the part the gesture began on, the one it computes from
    int anchor_ = -1;                             // the hit the gesture began on
    float down_y_ = 0.0f;
    juce::Rectangle<float> rectangle_; // the selection rectangle, in the roll's area

    juce::VBlankAttachment frames_;
};
} // namespace grms::ui
