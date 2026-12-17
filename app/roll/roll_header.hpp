// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// Above the roll of any kind (app/roll/roll_panel.hpp): the way back to the room, the card and the instrument composed
// for, the part the card plays (chosen in place with no list to open, app/widgets/choice_stepper.hpp; renamed by its
// pencil), buttons that make a new part, duplicate or remove this one (session/parts/part_list_editor.hpp) with no menu
// to open, the part's bars and signature (chosen in place too), the instrument heard alone or with the others, and for
// a hand pan the player's strong hand (a left-hander sees the roll mirrored, and plays the middle with the left hand
// first). A part chosen or made is the one the card plays. The parts, their bars and signature, the card and the player
// are changed in the session, each one step of its history.
#pragma once

#include <cstddef>
#include <functional>
#include <vector>

#include <juce_gui_basics/juce_gui_basics.h>

#include "app/audio/studio_audio.hpp"
#include "app/widgets/choice_stepper.hpp"
#include "app/widgets/icon_button.hpp"
#include "models/conductor.hpp"
#include "models/instrument_body.hpp"

namespace grms::ui
{
class RollHeader : public juce::Component
{
public:
    explicit RollHeader(StudioAudio& audio);

    std::function<void()> on_back;
    // the part composed now, the card's (another chosen, made, or this one removed: Section::NO_PART when none is
    // left)
    std::function<void(int)> on_part;
    // the instrument heard alone (true) or with the others
    std::function<void(bool)> on_solo;
    // the session's parts or player changed
    std::function<void()> on_changed;

    // instrument `instrument`'s part `part` on variant `variant` of section `section` shown, read from the session;
    // heard alone or not
    void show(std::size_t instrument, int section, int variant, int part, bool solo);

    // what the header shows, for the tests
    ChoiceStepper& parts() { return parts_; }
    ChoiceStepper& bars() { return bars_; }
    ChoiceStepper& signature() { return signature_; }

    void paint(juce::Graphics& g) override;
    void resized() override;

private:
    // the body of the instrument composed, if part_ is one of its parts
    const InstrumentBody* composed() const;
    void set_parts(const std::function<int(InstrumentBody&, Conductor&)>& edit);

    StudioAudio& audio_;
    std::size_t instrument_ = 0;
    int section_ = -1, variant_ = 0, part_ = -1;
    IconButton back_, new_part_, duplicate_, remove_;
    juce::Label title_;
    ChoiceStepper parts_, bars_, signature_;
    juce::ToggleButton solo_, left_handed_;
};
} // namespace grms::ui
