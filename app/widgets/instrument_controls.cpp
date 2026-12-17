// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "app/widgets/instrument_controls.hpp"

#include "app/style/typefaces.hpp"
#include "constants/ui/colours.hpp"
#include "constants/ui/conductor.hpp"
#include "constants/ui/sizes.hpp"
#include "constants/ui/stand.hpp"
#include "constants/ui/typography.hpp"

namespace grms::ui
{
juce::Rectangle<int> InstrumentControls::value_row(juce::Rectangle<int>& area)
{
    const auto row = area.removeFromTop(stand::VALUE_ROW);
    return row.withLeft(row.getCentreX()).withRight(row.getRight() + conductor::STEPPER_ARROW);
}

juce::Rectangle<int> InstrumentControls::rows() const { return getLocalBounds().reduced(spacing::XXL, 0); }

void InstrumentControls::paint_names(
    juce::Graphics& g, std::initializer_list<std::pair<const char*, const juce::Component*>> names) const
{
    g.setColour(juce::Colour(colours::TEXT_DIM));
    g.setFont(Typefaces::get().body(typography::BODY));
    const int left = rows().getX();
    for (const auto& [name, control] : names)
        if (control != nullptr)
            g.drawText(name, control->getBounds().withX(left).withWidth(control->getX() - left),
                       juce::Justification::centredLeft);
}

void InstrumentControls::add_stepper(ChoiceStepper& stepper)
{
    stepper.set_justification(juce::Justification::centredRight);
    stepper.set_text_height(typography::BODY);
    addAndMakeVisible(stepper);
}
} // namespace grms::ui
