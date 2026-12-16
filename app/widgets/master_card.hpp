// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// The master card (Anthony, 16/12/2026: at the conductor's right and always there, as a mixing desk's master): the
// piece's concrete order at a glance. A column a repeat of each card in the order the piece plays them
// (session/conductor/song_compiler.hpp, repeats), as wide as it lasts, under the card's name and the repeat's variant;
// a row an instrument, each cell the part it plays there in its colour, named when it fits, empty when it rests. The
// repeat playing lit, the playhead across it, the loop marked over the cards it plays; the instrument picked tinted.
// A click (or a drag) on the timeline places the playhead there. Over a repeat, the tooltip says which it is and, over
// a row, what its instrument plays there.
#pragma once

#include <cstddef>
#include <vector>

#include <juce_gui_basics/juce_gui_basics.h>

#include "app/audio/studio_audio.hpp"
#include "models/repeat_span.hpp"

namespace grms::ui
{
class MasterCard : public juce::Component, public juce::TooltipClient
{
public:
    explicit MasterCard(StudioAudio& audio);

    // the session opened or changed: the columns read again
    void refresh();
    // a frame of the display (the playhead read)
    void advance(double seconds);
    // the instrument picked (its index in the project), tinted
    void set_picked(std::size_t instrument);
    std::size_t picked() const { return picked_; }

    // the columns shown, the one playing (-1: none) and where the playhead is, in quarter notes of the piece (tests)
    const std::vector<RepeatSpan>& columns() const { return columns_; }
    int playing() const { return playing_; }
    // the timeline's x of the place `place` of the piece, and the place at `x`
    float x_of(double place) const;
    double place_at(float x) const;

    // what the tooltip says at `at`: the repeat under it, and the part of the instrument under it there
    juce::String tooltip_at(juce::Point<float> at) const;
    juce::String getTooltip() override { return tooltip_at(getMouseXYRelative().toFloat()); }

    void paint(juce::Graphics& g) override;
    void mouseDown(const juce::MouseEvent& e) override;
    void mouseDrag(const juce::MouseEvent& e) override;

private:
    // where the timeline is drawn: right of the instruments' names, under the rulers
    juce::Rectangle<float> timeline() const;
    float row_height() const;
    double length() const;
    // the playhead moved to the place under `x`, if it is played
    void locate(float x);

    StudioAudio& audio_;
    std::vector<RepeatSpan> columns_;
    std::vector<juce::String> names_;           // each card's
    std::vector<juce::String> instruments_;     // each instrument's
    std::vector<std::vector<int>> parts_;       // [instrument][column]: the part played, or Section::NO_PART
    std::vector<std::vector<juce::String>> part_names_; // [instrument][part]
    double place_ = -1.0;   // the playhead, -1: stopped
    int playing_ = -1;
    int loop_first_ = -1, loop_last_ = -1; // the columns looped, inclusive
    std::size_t picked_ = 0;
    double tempo_ = 0.0;
    juce::VBlankAttachment frames_;
};
} // namespace grms::ui
