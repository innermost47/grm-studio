// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "app/widgets/load_card.hpp"

#include <cmath>
#include <utility>

#include "app/style/typefaces.hpp"
#include "constants/ui/colours.hpp"
#include "constants/ui/load.hpp"
#include "constants/ui/sizes.hpp"
#include "constants/ui/typography.hpp"

namespace grms::ui
{
LoadCard::LoadCard(Shown shown, std::unique_ptr<InstrumentFigure> figure, bool played)
    : shown_(std::move(shown)), played_("play")
{
    if (figure != nullptr)
        picture_.show(std::move(figure));
    played_.setToggleState(played, juce::dontSendNotification);
    played_.setTooltip("Play this instrument on this machine");
    played_.onClick = [this] {
        if (on_played)
            on_played(played_.getToggleState());
    };
    addAndMakeVisible(picture_);
    addAndMakeVisible(played_);
}

void LoadCard::resized()
{
    auto area = getLocalBounds().reduced(spacing::SM);
    picture_.setBounds(area.removeFromLeft(load::PICTURE_WIDTH));
    played_.setBounds(area.removeFromRight(load::PICTURE_WIDTH / 2 + spacing::LG).withSizeKeepingCentre(
        load::PICTURE_WIDTH / 2 + spacing::LG, dimensions::BUTTON_HEIGHT));
}

void LoadCard::paint(juce::Graphics& g)
{
    const auto bounds = getLocalBounds().toFloat().reduced(borders::HAIRLINE / 2.0f);
    g.setColour(juce::Colour(colours::PANEL));
    g.fillRoundedRectangle(bounds, borders::CORNER);
    g.setColour(juce::Colour(played_.getToggleState() ? colours::ACCENT : colours::LINE));
    g.drawRoundedRectangle(bounds, borders::CORNER, borders::HAIRLINE);

    auto text = getLocalBounds()
                    .reduced(spacing::SM)
                    .withTrimmedLeft(load::PICTURE_WIDTH + spacing::LG)
                    .withTrimmedRight(played_.getWidth() + spacing::SM)
                    .reduced(0, spacing::SM);
    const auto line = [&text](float height) {
        return text.removeFromTop(static_cast<int>(height) + spacing::SM);
    };
    g.setColour(juce::Colour(colours::TEXT));
    g.setFont(Typefaces::get().strong(typography::BODY));
    g.drawText(shown_.name, line(typography::BODY), juce::Justification::centredLeft, true);
    g.setFont(Typefaces::get().body(typography::SMALL));
    g.setColour(juce::Colour(colours::TEXT_DIM));
    g.drawText(shown_.scale + juce::String::fromUTF8(" \xc2\xb7 ") + shown_.player, line(typography::SMALL),
               juce::Justification::centredLeft, true);
    g.drawText(juce::String(shown_.points) + juce::String::fromUTF8(" points \xc2\xb7 ") +
                   juce::String(static_cast<int>(std::lround(shown_.share * 100.0))) + " % of the machine",
               line(typography::SMALL), juce::Justification::centredLeft, true);
}
} // namespace grms::ui
