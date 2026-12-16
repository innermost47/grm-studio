// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// The width a dialog's button asks for: its text as the look and feel writes it (app/style/studio_look_and_feel.cpp),
// in upper case, with its margins; never under a dialog button's least width.
#pragma once

#include <algorithm>
#include <cmath>

#include <juce_gui_basics/juce_gui_basics.h>

#include "constants/ui/sizes.hpp"

namespace grms::ui
{
class ButtonWidth
{
public:
    static int of(juce::TextButton& button)
    {
        const juce::Font font = button.getLookAndFeel().getTextButtonFont(button, dimensions::BUTTON_HEIGHT);
        const auto text = static_cast<int>(
            std::ceil(juce::GlyphArrangement::getStringWidth(font, button.getButtonText().toUpperCase())));
        return std::max(dimensions::DIALOG_BUTTON, text + 2 * spacing::LG);
    }
};
} // namespace grms::ui
