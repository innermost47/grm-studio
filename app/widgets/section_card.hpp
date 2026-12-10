// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// A card of the conductor: a section of the piece (models/section.hpp). Its name (a double click renames it), its bars
// and repeats, its menu; a row per instrument of the session, the part it plays there with its miniature, or that it
// rests. The section playing is lit, the bar along its top filled as it goes; the sections selected are outlined. The
// strip it lies in (app/widgets/conductor_strip.hpp) moves it and asks which row a click falls on.
#pragma once

#include <cstddef>
#include <functional>
#include <optional>
#include <vector>

#include <juce_gui_basics/juce_gui_basics.h>

#include "app/widgets/icon_button.hpp"
#include "models/handpan/pattern.hpp"
#include "models/section.hpp"

namespace grms::ui
{
class SectionCard : public juce::Component
{
public:
    // what a row shows: the instrument, the part it plays (null: it rests) and its name, its fields
    struct Row
    {
        juce::String instrument;
        juce::String part;
        const handpan::Pattern* pattern = nullptr; // lives as long as the session's setup
        int fields = 0;
    };

    SectionCard();

    std::function<void()> on_menu;
    std::function<void(const juce::String&)> on_rename;

    void show(const Section& section, std::vector<Row> rows, bool selected);
    void set_playing(bool playing, double progress);

    // the instrument whose row lies at `y` (in the card), or none
    std::optional<std::size_t> row_at(int y) const;

    // the height a card of `rows` instruments asks for
    static int preferred_height(std::size_t rows);

    void paint(juce::Graphics& g) override;
    void resized() override;

private:
    juce::Label name_;
    IconButton menu_;
    Section section_;
    std::vector<Row> rows_;
    bool selected_ = false, playing_ = false;
    double progress_ = 0.0;
};
} // namespace grms::ui
