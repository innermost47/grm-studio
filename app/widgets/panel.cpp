// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "app/widgets/panel.hpp"

#include "app/style/typefaces.hpp"
#include "constants/ui/colours.hpp"
#include "constants/ui/sizes.hpp"
#include "constants/ui/typography.hpp"

namespace grms::ui
{
Panel::Panel(const juce::String& title) : title_(title) {}

void Panel::paint(juce::Graphics& g)
{
    const auto area = getLocalBounds().toFloat();
    g.setColour(juce::Colour(colours::PANEL));
    g.fillRoundedRectangle(area, borders::CORNER);
    g.setColour(juce::Colour(colours::LINE));
    g.drawRoundedRectangle(area.reduced(borders::HAIRLINE / 2.0f), borders::CORNER, borders::HAIRLINE);
    g.setColour(juce::Colour(colours::TEXT_DIM));
    g.setFont(Typefaces::get().heading(typography::SMALL));
    g.drawText(title_.toUpperCase(),
               getLocalBounds().removeFromTop(dimensions::PANEL_TITLE).reduced(spacing::LG, 0),
               juce::Justification::centredLeft, true);
}

juce::Rectangle<int> Panel::content() const
{
    return getLocalBounds().withTrimmedTop(dimensions::PANEL_TITLE).reduced(spacing::LG, 0).withTrimmedBottom(
        spacing::LG);
}
} // namespace grms::ui
