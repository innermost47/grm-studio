// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "app/widgets/section_card.hpp"

#include <algorithm>

#include "app/style/typefaces.hpp"
#include "app/widgets/music_text.hpp"
#include "app/widgets/part_miniature.hpp"
#include "app/widgets/removal_question.hpp"
#include "constants/ui/colours.hpp"
#include "constants/ui/conductor.hpp"
#include "constants/ui/sizes.hpp"
#include "constants/ui/typography.hpp"
#include "session/conductor/variant_editor.hpp"

namespace grms::ui
{
SectionCard::SectionCard()
    : duplicate_("Duplicate this section", Icon::duplicate), remove_("Remove this section", Icon::remove),
      bars_("Bars: scroll, or click either side"), signature_("Signature: scroll, or click either side"),
      repeats_("Repeats: scroll, or click either side")
{
    name_.setFont(Typefaces::get().strong(typography::BODY));
    name_.setColour(juce::Label::textColourId, juce::Colour(colours::TEXT));
    name_.setEditable(false, true, false);
    name_.onTextChange = [this] {
        if (on_rename)
            on_rename(name_.getText());
    };
    duplicate_.onClick = [this] {
        if (on_duplicate)
            on_duplicate();
    };
    remove_.onClick = [this] {
        RemovalQuestion::ask(*this, "Remove the card " + name_.getText() + "?", [this] {
            if (on_remove)
                on_remove();
        });
    };
    bars_.on_step = [this](int step) {
        if (on_bars)
            on_bars(step);
    };
    signature_.on_step = [this](int step) {
        if (on_signature)
            on_signature(step);
    };
    repeats_.on_step = [this](int step) {
        if (on_repeats)
            on_repeats(step);
    };
    variants_.on_show = [this](int variant) {
        if (on_show_variant)
            on_show_variant(variant);
    };
    variants_.on_add = [this] {
        if (on_add_variant)
            on_add_variant();
    };
    variants_.on_copy = [this](int from, int to) {
        if (on_copy_variant)
            on_copy_variant(from, to);
    };
    variants_.on_remove = [this](int variant) {
        RemovalQuestion::ask(*this,
                             "Remove variant " + juce::String(VariantEditor::letter(variant)) + " of the card " +
                                 name_.getText() + "? Its repeats play A instead.",
                             [this, variant] {
                                 if (on_remove_variant)
                                     on_remove_variant(variant);
                             });
    };
    order_.on_step = [this](int repeat, int step) {
        if (on_order)
            on_order(repeat, step);
    };
    for (juce::Component* c : std::initializer_list<juce::Component*>{&name_, &duplicate_, &remove_, &bars_,
                                                                       &signature_, &repeats_, &variants_, &order_})
        addAndMakeVisible(c);
}

void SectionCard::show(const Section& section, int shown, std::vector<Row> rows, bool selected, bool focused)
{
    variants_.show(section.variant_count(), shown);
    std::vector<int> order;
    for (int r = 0; r < std::max(1, section.repeats); ++r)
        order.push_back(section.variant_at(r));
    order_.show(std::move(order), section.variant_count());
    section_ = section;
    rows_ = std::move(rows);
    selected_ = selected;
    focused_ = focused;
    name_.setText(juce::String(section.name), juce::dontSendNotification);
    bars_.show(MusicText::bars(section.bars));
    signature_.show(MusicText::signature(section.signature));
    repeats_.show(juce::String::fromUTF8("\xc3\x97") + juce::String(section.repeats), section.repeats <= 1);
    while (parts_.size() > rows_.size())
        parts_.pop_back();
    while (parts_.size() < rows_.size())
    {
        const std::size_t row = parts_.size();
        auto part = std::make_unique<ChoiceStepper>("The part played here: scroll, or click either side; "
                                                    "double-click the row to compose it");
        part->set_justification(juce::Justification::centredRight);
        part->on_step = [this, row](int step) {
            if (on_part)
                on_part(row, step);
        };
        addAndMakeVisible(*part);
        parts_.push_back(std::move(part));
    }
    for (std::size_t r = 0; r < rows_.size(); ++r)
        parts_[r]->show(rows_[r].pattern != nullptr ? rows_[r].part : juce::String("rest"), rows_[r].pattern == nullptr);
    resized();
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
    auto top = header.removeFromTop(dimensions::ICON_BUTTON);
    remove_.setBounds(top.removeFromRight(dimensions::ICON_BUTTON));
    top.removeFromRight(spacing::XS);
    duplicate_.setBounds(top.removeFromRight(dimensions::ICON_BUTTON));
    name_.setBounds(top.withTrimmedLeft(-spacing::XS));
    auto meta = header.removeFromTop(conductor::META_ROW);
    meta.setX(meta.getX() - conductor::STEPPER_ARROW); // the arrows outside the card's text column
    for (ChoiceStepper* stepper : {&bars_, &signature_, &repeats_})
        stepper->setBounds(meta.removeFromLeft(stepper->preferred_width()));
    header.removeFromTop(spacing::XS);
    variants_.setBounds(header.removeFromTop(conductor::VARIANT_ROW));
    order_.setBounds(header.removeFromTop(conductor::ORDER_ROW));

    auto rows = getLocalBounds().withTrimmedTop(conductor::CARD_HEADER).reduced(spacing::MD, 0);
    for (std::size_t r = 0; r < parts_.size(); ++r)
    {
        auto area = rows.removeFromTop(conductor::PART_ROW);
        auto label = area.removeFromTop(static_cast<int>(typography::CAPTION) + spacing::SM).withTrimmedTop(spacing::XS);
        const int width = std::min(parts_[r]->preferred_width(), label.getWidth() / 2 + conductor::STEPPER_ARROW);
        parts_[r]->setBounds(label.removeFromRight(width).translated(conductor::STEPPER_ARROW, 0));
    }
}

void SectionCard::paint(juce::Graphics& g)
{
    const auto bounds = getLocalBounds().toFloat().reduced(borders::HAIRLINE / 2.0f);
    g.setColour(juce::Colour(colours::PANEL));
    g.fillRoundedRectangle(bounds, borders::CORNER);
    g.setColour(juce::Colour(selected_ || focused_ ? colours::ACCENT : colours::LINE));
    g.drawRoundedRectangle(bounds, borders::CORNER, focused_ ? borders::RING : borders::HAIRLINE);
    if (playing_)
    {
        auto track = bounds.withHeight(static_cast<float>(conductor::PROGRESS)).reduced(borders::CORNER, 0.0f);
        g.setColour(juce::Colour(colours::SIGNAL));
        g.fillRect(track.withWidth(track.getWidth() * static_cast<float>(progress_)));
    }

    auto rows = getLocalBounds().withTrimmedTop(conductor::CARD_HEADER).reduced(spacing::MD, 0);
    for (std::size_t r = 0; r < rows_.size(); ++r)
    {
        const Row& row = rows_[r];
        auto area = rows.removeFromTop(conductor::PART_ROW);
        if (row.composed)
        {
            g.setColour(juce::Colour(colours::ACCENT).withAlpha(conductor::ROW_TINT));
            g.fillRect(area.expanded(spacing::MD, 0).withTrimmedTop(static_cast<int>(borders::HAIRLINE)));
        }
        g.setColour(juce::Colour(colours::LINE));
        g.drawHorizontalLine(area.getY(), static_cast<float>(area.getX()), static_cast<float>(area.getRight()));
        auto label = area.removeFromTop(static_cast<int>(typography::CAPTION) + spacing::SM).withTrimmedTop(spacing::XS);
        g.setFont(Typefaces::get().body(typography::CAPTION));
        g.setColour(juce::Colour(colours::TEXT_DIM));
        const int beside = r < parts_.size() ? parts_[r]->getWidth() - conductor::STEPPER_ARROW + spacing::XS : 0;
        g.drawText(row.instrument, label.withTrimmedRight(beside), juce::Justification::centredLeft, true);
        if (row.pattern != nullptr)
        {
            const int steps = static_cast<int>(section_.once_beats() / row.pattern->step_beats() + 0.5);
            PartMiniature::paint(g, area.reduced(0, spacing::XS).toFloat(), *row.pattern, row.fields, steps);
        }
    }
}
} // namespace grms::ui
