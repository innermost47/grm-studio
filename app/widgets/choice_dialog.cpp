// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "app/widgets/choice_dialog.hpp"

#include <algorithm>
#include <cmath>

#include "app/style/typefaces.hpp"
#include "constants/ui/colours.hpp"
#include "constants/ui/sizes.hpp"
#include "constants/ui/typography.hpp"

namespace grms::ui
{
ChoiceDialog::ChoiceDialog(const juce::String& message, const juce::StringArray& answers) : message_(message)
{
    for (int i = 0; i < answers.size(); ++i)
    {
        auto button = std::make_unique<juce::TextButton>(answers[i]);
        if (i == 0) // the look and feel draws a button that is on in the accent
            button->setToggleState(true, juce::dontSendNotification);
        button->onClick = [this, i] {
            if (on_answer)
                on_answer(i);
        };
        addAndMakeVisible(*button);
        buttons_.push_back(std::move(button));
    }
}

juce::TextLayout ChoiceDialog::layout(float width) const
{
    juce::AttributedString text;
    text.append(message_, Typefaces::get().body(typography::BODY), juce::Colour(colours::TEXT));
    text.setWordWrap(juce::AttributedString::byWord);
    juce::TextLayout laid;
    laid.createLayout(text, width);
    return laid;
}

int ChoiceDialog::preferred_height(int width) const
{
    const auto text = static_cast<int>(std::ceil(layout(static_cast<float>(width)).getHeight()));
    return text + spacing::XL + dimensions::BUTTON_HEIGHT;
}

void ChoiceDialog::paint(juce::Graphics& g)
{
    const auto area = getLocalBounds().withTrimmedBottom(dimensions::BUTTON_HEIGHT + spacing::XL).toFloat();
    layout(area.getWidth()).draw(g, area);
}

void ChoiceDialog::resized()
{
    auto row = getLocalBounds().removeFromBottom(dimensions::BUTTON_HEIGHT);
    for (const auto& button : buttons_) // the first on the right
    {
        // as the look and feel writes it (app/style/studio_look_and_feel.cpp)
        const juce::Font font = getLookAndFeel().getTextButtonFont(*button, dimensions::BUTTON_HEIGHT);
        const auto text = static_cast<int>(
            std::ceil(juce::GlyphArrangement::getStringWidth(font, button->getButtonText().toUpperCase())));
        button->setBounds(row.removeFromRight(std::max(dimensions::DIALOG_BUTTON, text + 2 * spacing::LG)));
        row.removeFromRight(spacing::MD);
    }
}
} // namespace grms::ui
