// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// An instrument of a project too large for the machine, as the dialog that chooses what is played shows it
// (app/widgets/load_chooser.hpp; Anthony, 16/12/2026): its picture on the left (app/widgets/instrument_picture.hpp),
// on the right its name, its scale and its player, the points it radiates from and the share of the machine they
// take, and a box ticked when it is to be played.
#pragma once

#include <functional>
#include <optional>

#include <juce_gui_basics/juce_gui_basics.h>

#include "app/widgets/instrument_picture.hpp"
#include "models/handpan/sound_model.hpp"

namespace grms::ui
{
class LoadCard : public juce::Component
{
public:
    // what the card says of its instrument
    struct Shown
    {
        juce::String name, scale, player;
        int points = 0;
        double share = 0.0; // of the machine, its points alone
    };

    // `sound`: a hand pan's, drawn; the other kinds have no picture yet
    LoadCard(Shown shown, const std::optional<handpan::SoundModel>& sound, bool played);

    // the box ticked or not
    std::function<void(bool)> on_played;
    juce::ToggleButton& played() { return played_; }

    void paint(juce::Graphics& g) override;
    void resized() override;

private:
    Shown shown_;
    InstrumentPicture picture_;
    juce::ToggleButton played_;
};
} // namespace grms::ui
