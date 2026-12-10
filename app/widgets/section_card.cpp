// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "app/widgets/section_card.hpp"

#include "app/style/typefaces.hpp"
#include "app/widgets/part_miniature.hpp"
#include "constants/ui/colours.hpp"
#include "constants/ui/conductor.hpp"
#include "constants/ui/sizes.hpp"
#include "constants/ui/typography.hpp"

namespace grms::ui
{
namespace
{
juce::String bars_and_repeats(const Section& section)
{
    const juce::String bars = juce::String(section.bars) + (section.bars == 1 ? " bar" : " bars");
    const juce::String signature = juce::String(section.signature.numerator) + "/" +
                                   juce::String(section.signature.denominator);
    const juce::String times = section.repeats > 1 ? juce::String::fromUTF8("  \xc3\x97") + juce::String(section.repeats)
                                                   : juce::String();
    return bars + "  " + signature + times;
}
} // namespace

SectionCard::SectionCard() : menu_("Section", Icon::menu)
{
    name_.setFont(Typefaces::get().strong(typography::BODY));
    name_.setColour(juce::Label::textColourId, juce::Colour(colours::TEXT));
    name_.setEditable(false, true, false);
    name_.onTextChange = [this] {
        if (on_rename)
            on_rename(name_.getText());
    };
    menu_.onClick = [this] {
        if (on_menu)
            on_menu();
    };
    addAndMakeVisible(name_);
    addAndMakeVisible(menu_);
}

void SectionCard::show(const Section& section, std::vector<Row> rows, bool selected)
{
    section_ = section;
    rows_ = std::move(rows);
    selected_ = selected;
    name_.setText(juce::String(section.name), juce::dontSendNotification);
    repaint();
}

void SectionCard::set_playing(bool playing, double progress)
{
    if (playing == playing_ && (!playing || progress == progress_))
        return;
    playing_ = playing;
    progress_ = progress;
    repaint();
}

std::optional<std::size_t> SectionCard::row_at(int y) const
{
    const int top = y - conductor::CARD_HEADER;
    if (top < 0)
        return std::nullopt;
    const auto row = static_cast<std::size_t>(top / conductor::PART_ROW);
    return row < rows_.size() ? std::optional<std::size_t>(row) : std::nullopt;
}

int SectionCard::preferred_height(std::size_t rows)
{
    return conductor::CARD_HEADER + static_cast<int>(rows) * conductor::PART_ROW + spacing::MD;
}

void SectionCard::resized()
{
    auto header = getLocalBounds().removeFromTop(conductor::CARD_HEADER).reduced(spacing::MD, spacing::SM);
    menu_.setBounds(header.removeFromRight(dimensions::ICON_BUTTON).removeFromTop(dimensions::ICON_BUTTON));
    name_.setBounds(header.removeFromTop(dimensions::ICON_BUTTON).withTrimmedLeft(-spacing::XS));
}

void SectionCard::paint(juce::Graphics& g)
{
    const auto bounds = getLocalBounds().toFloat().reduced(borders::HAIRLINE / 2.0f);
    g.setColour(juce::Colour(colours::PANEL));
    g.fillRoundedRectangle(bounds, borders::CORNER);
    g.setColour(juce::Colour(selected_ ? colours::ACCENT : colours::LINE));
    g.drawRoundedRectangle(bounds, borders::CORNER, borders::HAIRLINE);
    if (playing_)
    {
        auto track = bounds.withHeight(static_cast<float>(conductor::PROGRESS)).reduced(borders::CORNER, 0.0f);
        g.setColour(juce::Colour(colours::SIGNAL));
        g.fillRect(track.withWidth(track.getWidth() * static_cast<float>(progress_)));
    }

    auto header = getLocalBounds().removeFromTop(conductor::CARD_HEADER).reduced(spacing::MD, spacing::SM);
    header.removeFromTop(dimensions::ICON_BUTTON);
    g.setFont(Typefaces::get().body(typography::CAPTION));
    g.setColour(juce::Colour(colours::TEXT_DIM));
    g.drawText(bars_and_repeats(section_), header, juce::Justification::centredLeft);

    auto rows = getLocalBounds().withTrimmedTop(conductor::CARD_HEADER).reduced(spacing::MD, 0);
    for (const Row& row : rows_)
    {
        auto area = rows.removeFromTop(conductor::PART_ROW);
        g.setColour(juce::Colour(colours::LINE));
        g.drawHorizontalLine(area.getY(), static_cast<float>(area.getX()), static_cast<float>(area.getRight()));
        auto label = area.removeFromTop(static_cast<int>(typography::CAPTION) + spacing::SM).withTrimmedTop(spacing::XS);
        g.setFont(Typefaces::get().body(typography::CAPTION));
        g.setColour(juce::Colour(colours::TEXT_DIM));
        g.drawText(row.instrument, label, juce::Justification::centredLeft, true);
        g.setColour(juce::Colour(row.pattern != nullptr ? colours::TEXT : colours::TEXT_DIM));
        g.drawText(row.pattern != nullptr ? row.part : juce::String("rest"), label, juce::Justification::centredRight,
                   true);
        if (row.pattern != nullptr)
        {
            const int steps = static_cast<int>(section_.once_beats() / row.pattern->step_beats() + 0.5);
            PartMiniature::paint(g, area.reduced(0, spacing::XS).toFloat(), *row.pattern, row.fields, steps);
        }
    }
}
} // namespace grms::ui
