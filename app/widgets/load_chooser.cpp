// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "app/widgets/load_chooser.hpp"

#include <algorithm>
#include <utility>

#include "app/style/typefaces.hpp"
#include "app/widgets/button_width.hpp"
#include "constants/ui/colours.hpp"
#include "constants/ui/load.hpp"
#include "constants/ui/sizes.hpp"
#include "constants/ui/typography.hpp"

namespace grms::ui
{
LoadChooser::LoadChooser(std::vector<Entry> entries, std::function<double(std::size_t)> load)
    : entries_(std::move(entries)), load_(std::move(load)), play_("Play the instruments ticked")
{
    view_.setViewedComponent(&list_, false);
    view_.setScrollBarsShown(true, false);
    view_.setScrollBarThickness(spacing::SM);
    for (std::size_t i = 0; i < entries_.size(); ++i)
    {
        played_.push_back(entries_[i].played);
        auto card = std::make_unique<LoadCard>(entries_[i].shown, std::move(entries_[i].figure), entries_[i].played);
        card->on_played = [this, i](bool played) {
            played_[i] = played;
            update();
        };
        list_.addAndMakeVisible(*card);
        cards_.push_back(std::move(card));
    }
    play_.setToggleState(true, juce::dontSendNotification); // the look and feel draws it in the accent
    play_.onClick = [this] {
        if (on_play)
            on_play(played_);
    };
    addAndMakeVisible(bar_);
    addAndMakeVisible(view_);
    addAndMakeVisible(play_);
    update();
}

void LoadChooser::update()
{
    std::size_t points = 0;
    for (std::size_t i = 0; i < entries_.size(); ++i)
        if (played_[i])
            points += static_cast<std::size_t>(entries_[i].shown.points);
    bar_.show(load_(points));
    play_.setEnabled(bar_.shown() <= 1.0);
    for (const std::unique_ptr<LoadCard>& card : cards_)
        card->repaint();
}

int LoadChooser::preferred_height() const
{
    const int shown = std::min(static_cast<int>(cards_.size()), load::CARDS_SHOWN);
    return load::MESSAGE_ROW + load::BAR_ROW + spacing::LG + shown * (load::CARD_HEIGHT + spacing::SM) + spacing::LG +
           dimensions::BUTTON_HEIGHT;
}

void LoadChooser::resized()
{
    auto area = getLocalBounds();
    area.removeFromTop(load::MESSAGE_ROW);
    bar_.setBounds(area.removeFromTop(load::BAR_ROW));
    area.removeFromTop(spacing::LG);
    auto buttons = area.removeFromBottom(dimensions::BUTTON_HEIGHT);
    play_.setBounds(buttons.removeFromRight(ButtonWidth::of(play_)));
    area.removeFromBottom(spacing::LG);
    view_.setBounds(area);
    const int inner = area.getWidth() - view_.getScrollBarThickness() - spacing::SM;
    int y = 0;
    for (const std::unique_ptr<LoadCard>& card : cards_)
    {
        card->setBounds(0, y, inner, load::CARD_HEIGHT);
        y += load::CARD_HEIGHT + spacing::SM;
    }
    list_.setSize(inner, y);
}

void LoadChooser::paint(juce::Graphics& g)
{
    g.setColour(juce::Colour(colours::TEXT));
    g.setFont(Typefaces::get().body(typography::BODY));
    g.drawFittedText("This project asks more than this machine plays. Tick the instruments to play; the others stay "
                     "in the project.",
                     getLocalBounds().removeFromTop(load::MESSAGE_ROW), juce::Justification::topLeft, 2, 1.0f);
}
} // namespace grms::ui
