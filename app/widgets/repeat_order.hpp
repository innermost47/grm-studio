// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// Which variant each repeat of a card plays (A A A B: a fill at the end), a cell a repeat, with no menu to open: a
// click on a cell, or the wheel over it, steps it to the next variant (round to A after the last). Its owner keeps the
// order and says what each cell plays, and which repeat plays now: a ring fills round its letter as it goes.
#pragma once

#include <functional>
#include <vector>

#include <juce_gui_basics/juce_gui_basics.h>

#include "app/roll/wheel_gestures.hpp"

namespace grms::ui
{
class RepeatOrder : public juce::Component, public juce::SettableTooltipClient
{
public:
    RepeatOrder();

    // repeat `repeat` asked to step `step` (+1, -1) through the variants
    std::function<void(int, int)> on_step;

    // the variant each repeat plays; `variants` of them; dimmed when there is only one
    void show(std::vector<int> order, int variants);

    // the repeat playing (-1: none) and how far through it (0 to 1)
    void set_playing(int repeat, double progress);
    int playing() const { return playing_; }

    // the repeat at `x`, or -1
    int repeat_at(float x) const;

    // variant `variant`'s letter in `cell`, in `colour`; ringed, the ring filled by `progress` of a turn, while it
    // plays (progress < 0: it does not)
    static void paint_letter(juce::Graphics& g, juce::Rectangle<float> cell, int variant, juce::Colour colour,
                             double progress);

    void paint(juce::Graphics& g) override;
    void mouseUp(const juce::MouseEvent& e) override;
    void mouseWheelMove(const juce::MouseEvent& e, const juce::MouseWheelDetails& wheel) override;

private:
    float cell_width() const;

    std::vector<int> order_;
    int variants_ = 1, playing_ = -1;
    double progress_ = 0.0;
    WheelGestures wheel_;
};
} // namespace grms::ui
