// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// The variants of a card, A to D (Anthony, 16/12/2026), with no menu to open: a click on a tab shows it (and composes
// it while the card is composed), a click on "+" makes a new variant, a copy of the one shown; a tab dragged onto
// another, or onto "+", copies its parts there; the cross on the shown tab, under the mouse, removes it (never the
// last). Its owner keeps the variants and says how many there are, which is shown and which plays now (a dot on it).
#pragma once

#include <functional>

#include <juce_gui_basics/juce_gui_basics.h>

namespace grms::ui
{
class VariantTabs : public juce::Component, public juce::SettableTooltipClient
{
public:
    VariantTabs();

    std::function<void(int)> on_show;        // the variant to show
    std::function<void()> on_add;            // a new variant, a copy of the one shown
    std::function<void(int, int)> on_copy;   // variant `from` copied onto slot `to` (past the last: a new one)
    std::function<void(int)> on_remove;      // the variant to remove

    // `count` variants, `shown` the one shown
    void show(int count, int shown);
    // the variant playing now (-1: none)
    void set_playing(int variant);
    int playing() const { return playing_; }

    // the slot at `x` (the "+" one past the last), or -1
    int slot_at(float x) const;
    // where slot `slot` is drawn
    juce::Rectangle<float> slot_bounds(int slot) const;

    void paint(juce::Graphics& g) override;
    void mouseMove(const juce::MouseEvent& e) override;
    void mouseExit(const juce::MouseEvent& e) override;
    void mouseDown(const juce::MouseEvent& e) override;
    void mouseDrag(const juce::MouseEvent& e) override;
    void mouseUp(const juce::MouseEvent& e) override;

private:
    juce::Rectangle<float> cross_bounds() const;
    int slots() const; // the tabs, and "+" while there is room

    int count_ = 1, shown_ = 0, playing_ = -1, over_ = -1, pressed_ = -1, target_ = -1;
    bool dragging_ = false;
};
} // namespace grms::ui
