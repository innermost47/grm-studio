// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// A name that can be renamed (a player, an instrument, a card): a pencil always drawn right after its text, so that
// what can be edited shows at first glance (Anthony, 16/12/2026), brighter under the mouse; a double-click on the name
// or a click on the pencil renames it.
#pragma once

#include <juce_gui_basics/juce_gui_basics.h>

namespace grms::ui
{
class NameLabel : public juce::Label
{
public:
    NameLabel(const juce::Font& typeface, const juce::String& tooltip);

    // where the pencil is drawn
    juce::Rectangle<float> pencil() const;

    void paint(juce::Graphics& g) override;
    void mouseUp(const juce::MouseEvent& event) override;
};
} // namespace grms::ui
