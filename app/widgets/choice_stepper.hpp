// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// A value chosen in place among its choices, with no menu to open (Anthony, 16/12/2026): the wheel (a swipe a step,
// app/roll/wheel_gestures.hpp), or a click on the arrow either side (always drawn, as the value in the accent: what
// can be changed shows it at first sight), steps to the choice before or after. Its owner keeps the choices and says
// what is shown. A value that can be renamed (a part) shows a pencil after its arrows: a click on it, or a
// double-click on the text, types over the name; then only the arrows and the wheel step.
#pragma once

#include <functional>

#include <juce_gui_basics/juce_gui_basics.h>

#include "app/roll/wheel_gestures.hpp"

namespace grms::ui
{
class ChoiceStepper : public juce::Component, public juce::SettableTooltipClient
{
public:
    explicit ChoiceStepper(const juce::String& tooltip);

    // a step asked: -1 the choice before, +1 the one after
    std::function<void(int)> on_step;
    // the name typed over the value's (set: it can be renamed)
    std::function<void(const juce::String&)> on_rename;

    // what is shown: `text`, dimmed when it is a lack (a rest), centred or against a side
    void show(const juce::String& text, bool dim = false);
    const juce::String& text() const { return text_; }
    void set_justification(juce::Justification justification);
    // the height of its text (typography.hpp), the caption's until told otherwise
    void set_text_height(float height);

    // the width its text, arrows and pencil ask for
    int preferred_width() const;

    // the name typed over, as the pencil starts it; where the pencil is drawn (empty when it cannot be renamed)
    void rename();
    juce::Rectangle<float> pencil() const;
    juce::TextEditor& editor() { return editor_; }

    void paint(juce::Graphics& g) override;
    void mouseEnter(const juce::MouseEvent& e) override;
    void mouseExit(const juce::MouseEvent& e) override;
    void mouseUp(const juce::MouseEvent& e) override;
    void mouseDoubleClick(const juce::MouseEvent& e) override;
    void resized() override;
    void enablementChanged() override;
    void mouseWheelMove(const juce::MouseEvent& e, const juce::MouseWheelDetails& wheel) override;

private:
    void step(int direction);
    // how wide its text is drawn, and where
    float text_width() const;
    juce::Rectangle<float> text_area() const;
    bool renamable() const { return static_cast<bool>(on_rename); }
    void finish_rename(bool keep);

    juce::String text_;
    bool dim_ = false, over_ = false;
    juce::Justification justification_ = juce::Justification::centredLeft;
    float text_height_;
    WheelGestures wheel_;
    juce::TextEditor editor_;
};
} // namespace grms::ui
