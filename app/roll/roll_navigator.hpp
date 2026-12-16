// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// The column left of the roll (Anthony, 16/12/2026): where the roll goes and what it hears, all of it in reach even
// with the conductor folded or small. The cards of the piece, each with its variants' letters: a click on a card
// composes its part there (the variant shown when it is the card composed, else A), on a letter that variant. The
// players and their instruments: a click on an instrument's name composes its part in the card, its box (always
// drawn) shows its notes under the part or hides them, in its colour on the roll (app/roll/ghost_painter.hpp); the
// instrument composed in the accent, with a pencil. What is composed is in the accent; what is ticked is kept with the
// instrument composed (session/parts/ghost_choices.hpp).
#pragma once

#include <cstddef>
#include <functional>
#include <vector>

#include <juce_gui_basics/juce_gui_basics.h>

#include "app/audio/studio_audio.hpp"

namespace grms::ui
{
class RollNavigator : public juce::Component, public juce::TooltipClient
{
public:
    explicit RollNavigator(StudioAudio& audio);

    // a part to compose: (instrument, section, variant)
    std::function<void(std::size_t, int, int)> on_compose;
    // an instrument's notes shown or hidden under the part
    std::function<void()> on_ghosts;

    // instrument `instrument`'s part on variant `variant` of section `section` composed: the rows read again
    void show(std::size_t instrument, int section, int variant);

    // the height its rows ask for
    int preferred_height() const;

    // what a click at `at` does (tests drive it so): a card or a variant composed, an instrument composed, a box ticked
    void click(juce::Point<float> at);
    // where a card's row is, a variant's letter on it, an instrument's name and its box
    juce::Point<float> card_point(int section) const;
    juce::Point<float> letter_point(int section, int variant) const;
    juce::Point<float> instrument_point(std::size_t instrument) const;
    juce::Point<float> box_point(std::size_t instrument) const;

    void paint(juce::Graphics& g) override;
    void mouseUp(const juce::MouseEvent& e) override;
    juce::String getTooltip() override;

private:
    enum class Kind
    {
        heading,
        card,
        player,
        instrument
    };
    struct Row // its rows, built by show
    {
        Kind kind = Kind::heading;
        juce::String text;
        int section = -1, variants = 0;
        std::size_t instrument = 0;
    };

    int row_at(float y) const;
    int row_of(Kind kind, int section, std::size_t instrument) const;
    float top_of(int row) const;
    float height_of(int row) const;
    juce::Rectangle<float> letter_area(int row, int variant) const;
    juce::Rectangle<float> box_area(int row) const;

    StudioAudio& audio_;
    std::vector<Row> rows_;
    std::size_t instrument_ = 0;
    int section_ = -1, variant_ = 0;
};
} // namespace grms::ui
