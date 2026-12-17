// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// A part of any kind composed (ticket 14; 16g for the didgeridoo): the roll of its kind (app/roll/kind_roll.hpp: a
// hand pan's, a didgeridoo's) between its header (the part, its bars and signature, a hand pan player's strong hand:
// app/roll/roll_header.hpp) and its commands (app/roll/roll_toolbar.hpp, those the roll offers).
// A part is composed on a card (Anthony, 16/12/2026): the card is looped with all its instruments (or this one alone),
// the part's changes heard as they are made; the part chosen or made is the one the card plays. Leaving gives the
// piece back, its clock at the card's start. Left of the roll, its navigator (app/roll/roll_navigator.hpp): the cards
// and the instruments to compose, and the others whose notes the roll shows under the part.
#pragma once

#include <cstddef>
#include <functional>
#include <memory>

#include <juce_gui_basics/juce_gui_basics.h>

#include "app/audio/studio_audio.hpp"
#include "app/roll/didgeridoo_roll.hpp"
#include "app/roll/hand_pan_roll.hpp"
#include "app/roll/kind_roll.hpp"
#include "app/roll/roll_header.hpp"
#include "app/roll/roll_navigator.hpp"
#include "app/roll/roll_toolbar.hpp"

namespace grms::ui
{
class RollPanel : public juce::Component
{
public:
    explicit RollPanel(StudioAudio& audio);

    // asked to leave (the back button, Escape with nothing selected)
    std::function<void()> on_leave;
    // the session's parts or player changed (the cards show them again)
    std::function<void()> on_changed;
    // a part asked to be composed from the navigator: (instrument, section, variant), through the studio's view
    std::function<void(std::size_t, int, int)> on_compose;
    // the toolbar's Undo (false) or Redo (true): the studio's history (app/studio_view.hpp)
    std::function<void(bool redo)> on_history;

    // the part instrument `instrument` plays on variant `variant` of section `section` composed, that variant looped
    void compose(std::size_t instrument, int section, int variant = 0);
    // the piece played again
    void leave();
    // the session opened or changed elsewhere: read again (the card followed where it moved; gone, left)
    void refresh();
    // the section composed on (Listening::PIECE: none), the instrument
    int section() const { return section_; }
    std::size_t instrument() const { return instrument_; }

    // the roll of the kind composed (a hand pan's until another kind is)
    KindRoll& roll() { return *roll_; }
    HandPanRoll* hand_pan_roll() { return dynamic_cast<HandPanRoll*>(roll_.get()); }
    DidgeridooRoll* didgeridoo_roll() { return dynamic_cast<DidgeridooRoll*>(roll_.get()); }
    RollNavigator& navigator() { return navigator_; }
    RollHeader& header() { return header_; }
    RollToolbar& toolbar() { return toolbar_; }

    void paint(juce::Graphics& g) override;
    void resized() override;

private:
    // what the others play in the card and variant composed, under the part
    void show_ghosts();
    void command(RollToolbar::Command command);
    void told();
    void listen();
    void show_part(int part);
    void show_header();
    // the roll of instrument `instrument`'s kind, made again when the kind composed changes
    void roll_kind(const InstrumentBody& body);

    StudioAudio& audio_;
    std::size_t instrument_ = 0;
    int section_ = -1, variant_ = 0;
    bool solo_ = false;
    RollHeader header_;
    std::unique_ptr<KindRoll> roll_;
    RollToolbar toolbar_;
    RollNavigator navigator_;
    juce::Viewport navigation_; // the navigator, scrolled when taller than the roll
};
} // namespace grms::ui
