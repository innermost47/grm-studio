// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "app/widgets/icon_button.hpp"

#include "app/style/icon_library.hpp"
#include "constants/ui/colours.hpp"
#include "constants/ui/sizes.hpp"

namespace grms::ui
{
IconButton::IconButton(const juce::String& name, Icon icon) : juce::Button(name), icon_(icon)
{
    setTooltip(name);
}

void IconButton::set_icon(Icon icon, const juce::String& name)
{
    if (icon == icon_ && name == getName())
        return;
    icon_ = icon;
    setName(name);
    setTooltip(name);
    repaint();
}

void IconButton::paintButton(juce::Graphics& g, bool highlighted, bool down)
{
    getLookAndFeel().drawButtonBackground(g, *this, findColour(juce::TextButton::buttonColourId), highlighted, down);
    const juce::Colour colour(getToggleState() ? colours::ACCENT : colours::TEXT);
    IconLibrary::get().draw(g, icon_, getLocalBounds().toFloat().reduced(dimensions::ICON_PADDING),
                            colour.withMultipliedAlpha(isEnabled() ? 1.0f : opacity::DISABLED));
}
} // namespace grms::ui
