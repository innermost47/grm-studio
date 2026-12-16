// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// The studio's window content (the validated mockup, 10/12/2026): the bar along the top, the room seen from the
// listener, the conductor under it (the transport and the cards of the piece), the column of the instrument picked;
// the sound card's settings and the studio's questions in a modal; one history of what is composed (undo, redo); the
// cards selected copied, cut, pasted, duplicated, cloned, removed by their usual keys. The keys 1 to 9 strike the
// hand pan's fields, the ding first. A part is composed by diving into its instrument (ticket 14): a hand pan
// double-clicked in the room, or a card's row double-clicked; the view glides to the player's place and the hand pan
// roll fades in over the room (app/roll/hand_pan_roll_panel.hpp), the card looped, until it is left.
#pragma once

#include <cstddef>
#include <functional>
#include <memory>

#include <juce_audio_utils/juce_audio_utils.h>
#include <juce_gui_basics/juce_gui_basics.h>

#include "app/audio/studio_audio.hpp"
#include "app/roll/hand_pan_roll_panel.hpp"
#include "app/widgets/choice_dialog.hpp"
#include "app/widgets/conductor_panel.hpp"
#include "app/widgets/instrument_panel.hpp"
#include "app/widgets/modal.hpp"
#include "app/widgets/room_view.hpp"
#include "app/widgets/split_handle.hpp"
#include "constants/ui/conductor.hpp"
#include "session/conductor/card_clipboard.hpp"
#include "app/widgets/top_bar.hpp"

namespace grms::ui
{
class StudioView : public juce::Component
{
public:
    explicit StudioView(StudioAudio& audio);

    // the session opened, or changed: every part reads it again
    void refresh();

    // a frame of the display at `seconds`, for a view drawn without one (each part follows the display by itself)
    void advance(double seconds);

    // the part hand pan `instrument` plays on variant `variant` of section `section` composed: the view dives into it
    void compose(std::size_t instrument, int section, int variant = 0);
    // hand pan `instrument` dived into, composing its part on the card playing, else the one selected, else the
    // first (made when there is none; a new part on a rest)
    void open_instrument(std::size_t instrument);
    ConductorPanel& conductor() { return conductor_; }
    // the height given to the conductor under the room (dragged by the bar between them; kept within the window)
    void set_conductor_height(int height);
    int conductor_height() const { return conductor_height_; }
    HandPanRollPanel& roll_panel() { return roll_panel_; }

    // the step of the studio's history last made undone, or the one last undone made again (every part reads the
    // session again); whether there was one
    bool undo();
    bool redo();

    // a question in a modal over the view (one at a time: a new one closes the last, unanswered); `answered` gets
    // the place of the answer clicked in `answers`, or -1 when the modal is closed, once the modal is gone
    void ask(const juce::String& title, const juce::String& message, const juce::StringArray& answers,
             std::function<void(int)> answered);
    // the question open, or null (tests)
    ChoiceDialog* question() { return question_.get(); }

    void paint(juce::Graphics& g) override;
    void resized() override;
    bool keyPressed(const juce::KeyPress& key) override;

private:
    void open_settings();
    void close_settings();
    void answer(int answer);
    // the usual edits of the cards selected, when the roll does not have the keyboard (Ctrl+C, X, V, D: duplicate, the
    // same parts; Ctrl+Shift+D: clone, their own copies; Delete), session/conductor/card_clipboard.hpp
    bool edit_cards(const juce::KeyPress& key);
    // how deep the view is in an instrument: the roll fades in over the room, and is gone once out
    void show_depth(double depth);

    StudioAudio& audio_;
    TopBar top_bar_;
    RoomView room_;
    ConductorPanel conductor_;
    SplitHandle split_;
    int conductor_height_ = conductor::PANEL_HEIGHT, dragged_from_ = 0;
    InstrumentPanel panel_;
    HandPanRollPanel roll_panel_;
    std::unique_ptr<juce::AudioDeviceSelectorComponent> device_selector_;
    std::unique_ptr<Modal> settings_;
    CardClipboard cards_;
    std::unique_ptr<ChoiceDialog> question_;
    std::unique_ptr<Modal> asked_;
    std::function<void(int)> answered_;
    int asked_count_ = 0; // which question an answer queued is for
};
} // namespace grms::ui
