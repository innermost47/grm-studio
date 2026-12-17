// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// A chip: a small button among many of its kind laid in rows (the profiles beside a roll's lanes), drawn on the same
// surface as every button (app/style/studio_look_and_feel.cpp) but its text as it is written, in the body face, with
// narrower margins, so that many fit beside one another. It never takes the keyboard.
#pragma once

#include <juce_gui_basics/juce_gui_basics.h>

namespace grms::ui
{
class ChipButton : public juce::TextButton
{
public:
    explicit ChipButton(const juce::String& label);

    // the width its text and margins ask for
    int fitted_width() const;

    void paintButton(juce::Graphics& g, bool highlighted, bool down) override;

private:
    static juce::Font font();
};
} // namespace grms::ui
