// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// A project larger than the machine plays, told in a modal (app/widgets/modal.hpp; Anthony, 16/12/2026): a card per
// instrument in a column that scrolls (app/widgets/load_card.hpp), each ticked or not, and over them the share of the
// machine what is ticked would take (app/widgets/load_bar.hpp), computed again at each tick; the instruments ticked
// played once it fits.
#pragma once

#include <cstddef>
#include <functional>
#include <memory>
#include <optional>
#include <vector>

#include <juce_gui_basics/juce_gui_basics.h>

#include "app/widgets/load_bar.hpp"
#include "app/widgets/load_card.hpp"
#include "models/handpan/sound_model.hpp"

namespace grms::ui
{
class LoadChooser : public juce::Component
{
public:
    // an instrument of the project: what its card says, what it looks like, whether it is ticked at first
    struct Entry
    {
        LoadCard::Shown shown;
        std::optional<handpan::SoundModel> sound; // a hand pan's, drawn; none: no picture yet
        bool played = false;
    };

    // `load`: the share of the machine some radiating points take (StudioSession::load)
    LoadChooser(std::vector<Entry> entries, std::function<double(std::size_t)> load);

    // the instruments to play, ticked or not, in the project's order
    std::function<void(const std::vector<bool>&)> on_play;

    int preferred_height() const;
    LoadCard& card(std::size_t i) { return *cards_.at(i); }
    LoadBar& bar() { return bar_; }
    juce::TextButton& play() { return play_; }

    void paint(juce::Graphics& g) override;
    void resized() override;

private:
    // the bar and the button as the boxes ticked say
    void update();

    std::vector<Entry> entries_;
    std::function<double(std::size_t)> load_;
    std::vector<bool> played_;
    LoadBar bar_;
    juce::Viewport view_;
    juce::Component list_;
    std::vector<std::unique_ptr<LoadCard>> cards_;
    juce::TextButton play_;
};
} // namespace grms::ui
