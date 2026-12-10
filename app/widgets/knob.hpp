// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// A knob and its caption beneath: a rotary slider dragged up and down or around, drawn by the look and feel.
#pragma once

#include <juce_gui_basics/juce_gui_basics.h>

namespace grms::ui
{
class Knob : public juce::Component
{
public:
    explicit Knob(const juce::String& caption);

    juce::Slider& slider() { return slider_; }

    void paint(juce::Graphics& g) override;
    void resized() override;

    // the size a knob asks for: its diameter, and its caption's line beneath
    static juce::Rectangle<int> preferred_size();

private:
    juce::Slider slider_;
    juce::String caption_;
};
} // namespace grms::ui
