// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// Above the hand pan roll: the way back to the room, the card and the instrument composed for, the part the card plays
// (chosen in place with no list to open, app/widgets/choice_stepper.hpp; renamed by its pencil), buttons that make a
// new part, duplicate or remove this one (session/parts/part_list_editor.hpp) with no menu to open, the part's bars and
// signature (chosen in place too), the instrument heard alone or with the others, and the player's strong hand (a
// left-hander sees the roll mirrored, and plays the middle with the left hand first). A part chosen or made is the one
// the card plays. The parts, the card and the player are changed in the session; the bars and the signature are
// changes to the part, asked of the roll so that they can be undone.
#pragma once

#include <cstddef>
#include <functional>
#include <vector>

#include <juce_gui_basics/juce_gui_basics.h>

#include "app/audio/studio_audio.hpp"
#include "app/widgets/choice_stepper.hpp"
#include "app/widgets/icon_button.hpp"
#include "models/conductor.hpp"
#include "models/handpan/hand_pan_part.hpp"
#include "models/handpan/pattern.hpp"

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
    // a change to the part composed (its bars, its signature)
    std::function<void(const std::function<void(handpan::Pattern&)>&)> on_change;
    // the session's parts or player changed
    std::function<void()> on_changed;

    // hand pan `instrument`'s part `part` on variant `variant` of section `section` shown, read from the session;
    // heard alone or not
    void show(std::size_t instrument, int section, int variant, int part, bool solo);

    // what the header shows, for the tests
    ChoiceStepper& parts() { return parts_; }
    ChoiceStepper& bars() { return bars_; }
    ChoiceStepper& signature() { return signature_; }

    void paint(juce::Graphics& g) override;
    void resized() override;

private:
    // the part composed, its bars and signature
    const handpan::Pattern* pattern() const;
    void set_parts(const std::function<int(std::vector<handpan::HandPanPart>&, Conductor&)>& edit);

    StudioAudio& audio_;
    std::size_t instrument_ = 0;
    int section_ = -1, variant_ = 0, part_ = -1;
    IconButton back_, new_part_, duplicate_, remove_;
    juce::Label title_;
    ChoiceStepper parts_, bars_, signature_;
    juce::ToggleButton solo_, left_handed_;
};
} // namespace grms::ui
