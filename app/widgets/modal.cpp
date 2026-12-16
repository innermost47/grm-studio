// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "app/widgets/modal.hpp"

#include <algorithm>

#include "app/style/typefaces.hpp"
#include "constants/ui/colours.hpp"
#include "constants/ui/sizes.hpp"
#include "constants/ui/typography.hpp"

namespace grms::ui
{
namespace
{
constexpr int TITLE_HEIGHT = 32; // the title's line, its close button on the right
} // namespace

Modal::Modal(const juce::String& title, juce::Component& content, int content_height, int width)
    : title_(title), content_(content), content_height_(content_height), width_(width), close_("Close", Icon::close)
{
    addAndMakeVisible(equations_);
    addAndMakeVisible(content_);
    addAndMakeVisible(close_);
    close_.onClick = [this] {
        if (on_close)
            on_close();
    };
}

juce::Rectangle<int> Modal::dialog() const
{
    const int height = 2 * dimensions::MODAL_PADDING + TITLE_HEIGHT + spacing::LG + content_height_;
    const juce::Rectangle<int> room = getLocalBounds().reduced(spacing::XXL);
    return getLocalBounds().withSizeKeepingCentre(std::min(width_, room.getWidth()), std::min(height, room.getHeight()));
}

void Modal::paint(juce::Graphics& g)
{
    g.fillAll(juce::Colour(colours::WINDOW).withAlpha(opacity::VEIL));
    const auto box = dialog().toFloat();
    g.setColour(juce::Colour(colours::PANEL));
    g.fillRoundedRectangle(box, borders::CORNER);
    g.setColour(juce::Colour(colours::LINE));
    g.drawRoundedRectangle(box.reduced(borders::HAIRLINE / 2.0f), borders::CORNER, borders::HAIRLINE);
    const float divider = box.getX() + static_cast<float>(dimensions::MODAL_SIDE);
    g.fillRect(juce::Rectangle<float>(divider, box.getY() + static_cast<float>(spacing::LG), borders::HAIRLINE,
                                      box.getHeight() - 2.0f * static_cast<float>(spacing::LG)));

    auto main = dialog().withTrimmedLeft(dimensions::MODAL_SIDE).reduced(dimensions::MODAL_PADDING);
    g.setColour(juce::Colour(colours::TEXT));
    g.setFont(Typefaces::get().strong(typography::HEADING));
    g.drawText(title_, main.removeFromTop(TITLE_HEIGHT).withTrimmedRight(dimensions::ICON_BUTTON),
               juce::Justification::centredLeft, true);
}

void Modal::resized()
{
    const auto box = dialog();
    equations_.setBounds(box.withWidth(dimensions::MODAL_SIDE));
    auto main = box.withTrimmedLeft(dimensions::MODAL_SIDE).reduced(dimensions::MODAL_PADDING);
    auto title = main.removeFromTop(TITLE_HEIGHT);
    close_.setBounds(title.removeFromRight(dimensions::ICON_BUTTON).withSizeKeepingCentre(dimensions::ICON_BUTTON,
                                                                                         dimensions::ICON_BUTTON));
    main.removeFromTop(spacing::LG);
    content_.setBounds(main);
}
} // namespace grms::ui
