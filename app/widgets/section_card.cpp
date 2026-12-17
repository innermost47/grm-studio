// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "app/widgets/section_card.hpp"

#include <algorithm>

#include "app/roll/lane_curve.hpp"
#include "app/style/typefaces.hpp"
#include "app/widgets/music_text.hpp"
#include "app/widgets/part_miniature.hpp"
#include "app/widgets/removal_question.hpp"
#include "constants/ui/colours.hpp"
#include "instruments/didgeridoo/didgeridoo_lanes.hpp"
#include "constants/ui/conductor.hpp"
#include "constants/ui/sizes.hpp"
#include "constants/ui/typography.hpp"
#include "session/conductor/variant_editor.hpp"

namespace grms::ui
{
SectionCard::SectionCard()
    : name_(Typefaces::get().strong(typography::BODY), "Double-click or click the pencil to rename"),
      fold_("Fold this card", Icon::fold), duplicate_("Duplicate this section", Icon::duplicate),
      remove_("Remove this section", Icon::remove),
      bars_("Bars: scroll, or click either side"), signature_("Signature: scroll, or click either side"),
      repeats_("Repeats: scroll, or click either side")
{
    name_.onTextChange = [this] {
        if (on_rename)
            on_rename(name_.getText());
    };
    fold_.onClick = [this] {
        if (on_fold)
            on_fold();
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
    for (juce::Component* c : std::initializer_list<juce::Component*>{&name_, &fold_, &duplicate_, &remove_, &bars_,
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
    shown_ = shown;
    rows_ = std::move(rows);
    fold_.set_icon(section.folded ? Icon::unfold : Icon::fold,
                   section.folded ? "Unfold this card" : "Fold this card to a narrow view");
    setTooltip(section.folded ? juce::String::fromUTF8(section.name.c_str()) +
                                    " (folded): the arrow unfolds it; click to select it, drag it to move it"
                              : juce::String());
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
        parts_[r]->show(rows_[r].plays ? rows_[r].part : juce::String("rest"), !rows_[r].plays);
    resized();
    repaint();
}

void SectionCard::set_playing(int repeat, int variant, double progress)
{
    order_.set_playing(repeat, progress);
    variants_.set_playing(repeat >= 0 ? variant : -1);
    if (repeat == playing_repeat_ && (repeat < 0 || (variant == playing_variant_ && progress == progress_)))
        return;
    playing_repeat_ = repeat;
    playing_variant_ = variant;
    progress_ = progress;
    repaint();
}

std::optional<std::size_t> SectionCard::row_at(int y) const
{
    const int top = y - conductor::CARD_HEADER;
    if (top < 0 || section_.folded)
        return std::nullopt;
    const auto row = static_cast<std::size_t>(top / conductor::PART_ROW);
    return row < rows_.size() ? std::optional<std::size_t>(row) : std::nullopt;
}

int SectionCard::preferred_height(std::size_t rows)
{
    return conductor::CARD_HEADER + static_cast<int>(rows) * conductor::PART_ROW + conductor::CARD_PADDING;
}

int SectionCard::width(bool folded) { return folded ? conductor::FOLDED_WIDTH : conductor::CARD_WIDTH; }

void SectionCard::resized()
{
    for (juce::Component* child : getChildren())
        child->setVisible(!section_.folded || child == &fold_);
    if (section_.folded)
    {
        fold_.setBounds(getLocalBounds()
                            .reduced(spacing::MD, 0)
                            .withTrimmedTop(conductor::CARD_PADDING)
                            .removeFromTop(dimensions::ICON_BUTTON)); // level with the buttons of an open card
        return;
    }
    auto header = getLocalBounds()
                      .removeFromTop(conductor::CARD_HEADER)
                      .withTrimmedTop(conductor::CARD_PADDING)
                      .withTrimmedBottom(spacing::SM)
                      .reduced(conductor::CARD_PADDING, 0);
    auto top = header.removeFromTop(dimensions::ICON_BUTTON);
    remove_.setBounds(top.removeFromRight(dimensions::ICON_BUTTON));
    top.removeFromRight(spacing::XS);
    duplicate_.setBounds(top.removeFromRight(dimensions::ICON_BUTTON));
    top.removeFromRight(spacing::XS);
    fold_.setBounds(top.removeFromRight(dimensions::ICON_BUTTON));
    name_.setBounds(top.withTrimmedLeft(-spacing::XS));
    auto meta = header.removeFromTop(conductor::META_ROW);
    meta.setX(meta.getX() - conductor::STEPPER_ARROW); // the arrows outside the card's text column
    for (ChoiceStepper* stepper : {&bars_, &signature_, &repeats_})
        stepper->setBounds(meta.removeFromLeft(stepper->preferred_width()));
    header.removeFromTop(spacing::XS);
    variants_.setBounds(header.removeFromTop(conductor::VARIANT_ROW));
    order_.setBounds(header.removeFromTop(conductor::ORDER_ROW));

    auto rows = getLocalBounds().withTrimmedTop(conductor::CARD_HEADER).reduced(conductor::CARD_PADDING, 0);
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
    if (section_.folded)
    {
        paint_folded(g);
        return;
    }
    const bool shown_plays = playing_repeat_ >= 0 && playing_variant_ == shown_;

    auto rows = getLocalBounds().withTrimmedTop(conductor::CARD_HEADER).reduced(conductor::CARD_PADDING, 0);
    for (std::size_t r = 0; r < rows_.size(); ++r)
    {
        const Row& row = rows_[r];
        auto area = rows.removeFromTop(conductor::PART_ROW);
        if (row.composed)
        {
            g.setColour(juce::Colour(colours::ACCENT).withAlpha(conductor::ROW_TINT));
            g.fillRect(area.expanded(conductor::CARD_PADDING, 0).withTrimmedTop(static_cast<int>(borders::HAIRLINE)));
        }
        g.setColour(juce::Colour(colours::LINE));
        g.drawHorizontalLine(area.getY(), static_cast<float>(area.getX()), static_cast<float>(area.getRight()));
        auto label = area.removeFromTop(static_cast<int>(typography::CAPTION) + spacing::SM).withTrimmedTop(spacing::XS);
        const Typefaces& faces = Typefaces::get();
        g.setFont(row.picked ? faces.strong(typography::CAPTION) : faces.body(typography::CAPTION));
        g.setColour(juce::Colour(row.picked ? colours::ACCENT : colours::TEXT_DIM));
        const int beside = r < parts_.size() ? parts_[r]->getWidth() - conductor::STEPPER_ARROW + spacing::XS : 0;
        g.drawText(row.instrument, label.withTrimmedRight(beside), juce::Justification::centredLeft, true);
        if (row.pattern != nullptr)
        {
            const int steps = static_cast<int>(section_.once_beats() / row.pattern->step_beats() + 0.5);
            const juce::Rectangle<float> miniature = area.reduced(0, spacing::XS).toFloat();
            PartMiniature::paint(g, miniature, *row.pattern, row.fields, steps);
            paint_progress(g, miniature, shown_plays);
        }
        else if (row.feel != nullptr)
        {
            const juce::Rectangle<float> miniature = area.reduced(0, spacing::XS).toFloat();
            paint_lanes(g, miniature, *row.feel);
            paint_progress(g, miniature, shown_plays);
        }
    }
}

void SectionCard::paint_progress(juce::Graphics& g, juce::Rectangle<float> area, bool playing) const
{
    if (!playing)
        return;
    g.setColour(juce::Colour(colours::SIGNAL));
    const float x = area.getX() + area.getWidth() * static_cast<float>(progress_);
    g.drawLine(x, area.getY(), x, area.getBottom(), borders::HAIRLINE);
}

void SectionCard::paint_lanes(juce::Graphics& g, juce::Rectangle<float> area, const didgeridoo::DidgeridooPart& part) const
{
    // the part looped along the card's bar, its seven lanes one under another
    const auto specs = didgeridoo::DidgeridooLanes::specs();
    const double once = section_.once_beats(), length = didgeridoo::DidgeridooLanes::beats(part.signature, part.bars);
    if (once <= 0.0 || length <= 0.0)
        return;
    const float tile = area.getWidth() * static_cast<float>(length / once);
    const float band = area.getHeight() / static_cast<float>(specs.size());
    const juce::Graphics::ScopedSaveState state(g);
    g.reduceClipRegion(area.toNearestInt());
    for (std::size_t l = 0; l < specs.size(); ++l)
        for (float x = area.getX(); x < area.getRight() - 0.5f; x += tile)
            LaneCurve::paint(g, part.lanes.knots[l], specs[l],
                             {x, area.getY() + band * static_cast<float>(l), tile, band}, juce::Colour(colours::DIDGERIDOO),
                             conductor::LANE_MINIATURE_STROKE);
}

void SectionCard::paint_folded(juce::Graphics& g)
{
    auto area = getLocalBounds().toFloat().withTrimmedTop(static_cast<float>(fold_.getBottom() + spacing::SM));
    const auto ring = area.removeFromTop(static_cast<float>(conductor::ORDER_ROW))
                          .withSizeKeepingCentre(conductor::ORDER_ROW, conductor::ORDER_ROW);
    if (playing_repeat_ >= 0)
        RepeatOrder::paint_letter(g, ring, playing_variant_,
                                  juce::Colour(playing_variant_ > 0 ? colours::ACCENT : colours::TEXT), progress_);
    area = area.withTrimmedTop(static_cast<float>(spacing::SM)).reduced(0.0f, static_cast<float>(spacing::SM));
    juce::Graphics::ScopedSaveState state(g);
    g.addTransform(juce::AffineTransform::rotation(-juce::MathConstants<float>::halfPi, area.getCentreX(),
                                                   area.getCentreY()));
    g.setFont(Typefaces::get().strong(typography::BODY));
    g.setColour(juce::Colour(colours::TEXT));
    g.drawText(name_.getText(), area.withSizeKeepingCentre(area.getHeight(), area.getWidth()),
               juce::Justification::centredRight, true); // read upwards, its end under the ring
}
} // namespace grms::ui
