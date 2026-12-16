// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// A card of the conductor: a section of the piece (models/section.hpp), set with no menu to open (Anthony,
// 16/12/2026). Its name (a double click renames it), its bars, signature and repeats each chosen in place
// (app/widgets/choice_stepper.hpp), a button that duplicates it and one that removes it; a row per instrument of the
// session, the part it plays there chosen in place among its parts (or a rest), over its miniature. The section
// playing is lit, the bar along its top filled as it goes; the sections selected are outlined. While a part is
// composed, its card is outlined, its row tinted, and the rows of the other cards that play the same part too. The
// strip it lies in (app/widgets/conductor_strip.hpp) moves it and asks which row a click falls on.
#pragma once

#include <cstddef>
#include <functional>
#include <memory>
#include <optional>
#include <vector>

#include <juce_gui_basics/juce_gui_basics.h>

#include "app/widgets/choice_stepper.hpp"
#include "app/widgets/icon_button.hpp"
#include "models/handpan/pattern.hpp"
#include "models/section.hpp"

namespace grms::ui
{
class SectionCard : public juce::Component
{
public:
    // what a row shows: the instrument, the part it plays (null: it rests) and its name, its fields; whether it is the
    // part composed, here or on another card
    struct Row
    {
        juce::String instrument;
        juce::String part;
        const handpan::Pattern* pattern = nullptr; // lives as long as the session's setup
        int fields = 0;
        bool composed = false;
    };

    SectionCard();

    std::function<void(const juce::String&)> on_rename;
    std::function<void()> on_duplicate, on_remove;
    // a step (-1, +1) asked through the bars', the signature's or the repeats' choices
    std::function<void(int)> on_bars, on_signature, on_repeats;
    // a step (-1, +1) asked through the parts row `row` may play
    std::function<void(std::size_t, int)> on_part;

    // `focused`: the card a part of which is composed
    void show(const Section& section, std::vector<Row> rows, bool selected, bool focused);
    void set_playing(bool playing, double progress);

    // the instrument whose row lies at `y` (in the card), or none
    std::optional<std::size_t> row_at(int y) const;

    // the height a card of `rows` instruments asks for
    static int preferred_height(std::size_t rows);

    void paint(juce::Graphics& g) override;
    void resized() override;

private:
    juce::Label name_;
    IconButton duplicate_, remove_;
    ChoiceStepper bars_, signature_, repeats_;
    std::vector<std::unique_ptr<ChoiceStepper>> parts_;
    Section section_;
    std::vector<Row> rows_;
    bool selected_ = false, focused_ = false, playing_ = false;
    double progress_ = 0.0;
};
} // namespace grms::ui
