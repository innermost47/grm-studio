// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "app/widgets/chip_button.hpp"

#include <cmath>

#include "app/style/typefaces.hpp"
#include "constants/ui/colours.hpp"
#include "constants/ui/sizes.hpp"
#include "constants/ui/typography.hpp"

namespace grms::ui
{
ChipButton::ChipButton(const juce::String& label) : juce::TextButton(label)
{
    setWantsKeyboardFocus(false);
    setMouseClickGrabsKeyboardFocus(false);
}

juce::Font ChipButton::font() { return Typefaces::get().body(typography::BODY); }

int ChipButton::fitted_width() const
{
    return static_cast<int>(std::ceil(juce::GlyphArrangement::getStringWidth(font(), getButtonText()))) +
           2 * spacing::MD;
}

void ChipButton::paintButton(juce::Graphics& g, bool highlighted, bool down)
{
    getLookAndFeel().drawButtonBackground(g, *this, findColour(buttonColourId), highlighted, down);
    const juce::Colour colour(getToggleState() ? colours::ACCENT : colours::TEXT);
    g.setColour(colour.withMultipliedAlpha(isEnabled() ? 1.0f : opacity::DISABLED));
    g.setFont(font());
    g.drawText(getButtonText(), getLocalBounds().reduced(spacing::MD, 0), juce::Justification::centred, false);
}
} // namespace grms::ui
