// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "app/widgets/knob.hpp"

#include "app/style/typefaces.hpp"
#include "constants/ui/colours.hpp"
#include "constants/ui/sizes.hpp"
#include "constants/ui/typography.hpp"

namespace grms::ui
{
Knob::Knob(const juce::String& caption) : caption_(caption)
{
    slider_.setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);
    slider_.setTextBoxStyle(juce::Slider::NoTextBox, false, 0, 0);
    addAndMakeVisible(slider_);
}

void Knob::paint(juce::Graphics& g)
{
    g.setColour(juce::Colour(colours::TEXT_DIM).withMultipliedAlpha(isEnabled() ? 1.0f : opacity::DISABLED));
    g.setFont(Typefaces::get().body(typography::CAPTION));
    g.drawText(caption_, getLocalBounds().removeFromBottom(dimensions::CAPTION), juce::Justification::centred, true);
}

void Knob::resized()
{
    slider_.setBounds(getLocalBounds().withTrimmedBottom(dimensions::CAPTION));
}

juce::Rectangle<int> Knob::preferred_size()
{
    return {dimensions::KNOB + 2 * spacing::XL, dimensions::KNOB + dimensions::CAPTION};
}
} // namespace grms::ui
