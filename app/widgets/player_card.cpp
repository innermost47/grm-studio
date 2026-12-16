// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "app/widgets/player_card.hpp"

#include <initializer_list>
#include <utility>

#include "app/style/typefaces.hpp"
#include "app/widgets/removal_question.hpp"
#include "constants/ui/colours.hpp"
#include "constants/ui/sizes.hpp"
#include "constants/ui/stand.hpp"
#include "constants/ui/typography.hpp"

namespace grms::ui
{
namespace
{
void style_name(juce::Label& label, const juce::Font& font)
{
    label.setFont(font);
    label.setColour(juce::Label::textColourId, juce::Colour(colours::TEXT));
    label.setEditable(false, true, false);
    label.setMinimumHorizontalScale(1.0f);
}
} // namespace

PlayerCard::PlayerCard()
    : posture_("Seated or standing: scroll, or click either side"),
      stand_("The whole stand lower or higher: scroll, or click either side"),
      remove_("Take this player away", Icon::remove)
{
    style_name(name_, Typefaces::get().strong(typography::BODY));
    name_.setTooltip("Double-click to rename");
    name_.onTextChange = [this] {
        if (on_rename)
            on_rename(name_.getText());
    };
    posture_.set_justification(juce::Justification::centredRight);
    posture_.on_step = [this](int step) {
        if (on_posture)
            on_posture(step);
    };
    stand_.set_justification(juce::Justification::centredRight);
    stand_.on_step = [this](int step) {
        if (on_stand)
            on_stand(step);
    };
    remove_.onClick = [this] {
        const auto instruments = static_cast<int>(shown_.rows.size());
        RemovalQuestion::ask(*this,
                             "Take " + shown_.name + " away" +
                                 (instruments == 0 ? juce::String("?")
                                  : instruments == 1
                                      ? juce::String(", with the instrument of their stand?")
                                      : ", with the " + juce::String(instruments) + " instruments of their stand?"),
                             [this] {
                                 if (on_remove)
                                     on_remove();
                             });
    };
    add_.onClick = [this] {
        if (on_add)
            on_add();
    };
    for (juce::Component* part : std::initializer_list<juce::Component*>{&name_, &posture_, &stand_, &remove_, &add_})
        addAndMakeVisible(*part);
}

void PlayerCard::show(Shown shown)
{
    shown_ = std::move(shown);
    name_.setText(shown_.name, juce::dontSendNotification);
    posture_.show(shown_.posture);
    stand_.show(shown_.stand);
    stand_.setVisible(shown_.stand.isNotEmpty());
    remove_.setEnabled(shown_.removable);
    add_.setButtonText("+  " + shown_.adds);
    add_.setEnabled(shown_.refusal.isEmpty());
    add_.setTooltip(shown_.refusal.isEmpty() ? "Add a " + shown_.adds.toLowerCase() + " to this player's stand"
                                             : shown_.refusal);
    while (names_.size() > shown_.rows.size())
    {
        names_.pop_back();
        scales_.pop_back();
        removes_.pop_back();
    }
    while (names_.size() < shown_.rows.size())
    {
        const std::size_t row = names_.size();
        auto name = std::make_unique<juce::Label>();
        style_name(*name, Typefaces::get().body(typography::BODY));
        name->setTooltip("Click to pick, double-click to rename");
        name->addMouseListener(this, false); // a click picks the row
        name->onTextChange = [this, row, label = name.get()] {
            if (on_rename_instrument)
                on_rename_instrument(row, label->getText());
        };
        auto scale = std::make_unique<ChoiceStepper>("Scale: scroll, or click either side");
        scale->set_justification(juce::Justification::centredRight);
        scale->on_step = [this, row](int step) {
            if (on_scale)
                on_scale(row, step);
        };
        auto remove = std::make_unique<IconButton>("Take this instrument away", Icon::remove);
        remove->onClick = [this, row] {
            RemovalQuestion::ask(*this,
                                 "Take " + shown_.rows[row].name + " away from the stand of " + shown_.name + "?",
                                 [this, row] {
                                     if (on_remove_instrument)
                                         on_remove_instrument(row);
                                 });
        };
        addAndMakeVisible(*name);
        addAndMakeVisible(*scale);
        addAndMakeVisible(*remove);
        names_.push_back(std::move(name));
        scales_.push_back(std::move(scale));
        removes_.push_back(std::move(remove));
    }
    for (std::size_t r = 0; r < shown_.rows.size(); ++r)
    {
        names_[r]->setText(shown_.rows[r].name, juce::dontSendNotification);
        names_[r]->setColour(juce::Label::textColourId,
                             juce::Colour(shown_.rows[r].played ? colours::TEXT : colours::TEXT_DIM));
        scales_[r]->show(shown_.rows[r].played ? shown_.rows[r].scale
                                               : shown_.rows[r].scale + juce::String::fromUTF8(" \xc2\xb7 not played"),
                         !shown_.rows[r].played);
    }
    resized();
    repaint();
}

int PlayerCard::preferred_height(std::size_t rows, bool refused)
{
    return stand::PLAYER_ROW + static_cast<int>(rows) * stand::INSTRUMENT_ROW + spacing::SM + stand::ADD_ROW +
           (refused ? stand::REASON_ROW : 0) + spacing::MD;
}

juce::Rectangle<int> PlayerCard::row_area(std::size_t row) const
{
    return getLocalBounds()
        .reduced(spacing::MD, 0)
        .withTrimmedTop(stand::PLAYER_ROW + static_cast<int>(row) * stand::INSTRUMENT_ROW)
        .withHeight(stand::INSTRUMENT_ROW);
}

std::optional<std::size_t> PlayerCard::row_at(int y) const
{
    for (std::size_t r = 0; r < shown_.rows.size(); ++r)
        if (y >= row_area(r).getY() && y < row_area(r).getBottom())
            return r;
    return std::nullopt;
}

void PlayerCard::resized()
{
    auto area = getLocalBounds().reduced(spacing::MD, 0);
    auto top = area.removeFromTop(stand::PLAYER_ROW).reduced(0, (stand::PLAYER_ROW - dimensions::ICON_BUTTON) / 2);
    remove_.setBounds(top.removeFromRight(dimensions::ICON_BUTTON));
    top.removeFromRight(spacing::SM);
    posture_.setBounds(top.removeFromRight(posture_.preferred_width()));
    if (stand_.isVisible())
        stand_.setBounds(top.removeFromRight(stand_.preferred_width()));
    name_.setBounds(top.withTrimmedLeft(-spacing::XS));
    for (std::size_t r = 0; r < names_.size(); ++r)
    {
        auto row = area.removeFromTop(stand::INSTRUMENT_ROW).reduced(0, spacing::XS);
        // in the column of the player's own button: the scales line up with the posture
        removes_[r]->setBounds(
            row.removeFromRight(dimensions::ICON_BUTTON).withSizeKeepingCentre(row.getHeight(), row.getHeight()));
        row.removeFromRight(spacing::SM);
        names_[r]->setBounds(row.removeFromLeft(row.getWidth() / 2).withTrimmedLeft(-spacing::XS));
        scales_[r]->setBounds(row);
    }
    area.removeFromTop(spacing::SM);
    add_.setBounds(area.removeFromTop(stand::ADD_ROW).reduced(0, spacing::XS).removeFromLeft(area.getWidth() / 2));
}

void PlayerCard::paint(juce::Graphics& g)
{
    const auto bounds = getLocalBounds().toFloat().reduced(borders::HAIRLINE / 2.0f);
    g.setColour(juce::Colour(colours::PANEL));
    g.fillRoundedRectangle(bounds, borders::CORNER);
    g.setColour(juce::Colour(colours::LINE));
    g.drawRoundedRectangle(bounds, borders::CORNER, borders::HAIRLINE);
    for (std::size_t r = 0; r < shown_.rows.size(); ++r)
    {
        const Row& row = shown_.rows[r];
        const auto area = row_area(r);
        if (row.picked)
        {
            g.setColour(juce::Colour(colours::ACCENT).withAlpha(stand::PICKED_TINT));
            g.fillRect(area.expanded(spacing::MD, 0).withTrimmedTop(static_cast<int>(borders::HAIRLINE)));
        }
        g.setColour(juce::Colour(colours::LINE));
        g.drawHorizontalLine(area.getY(), static_cast<float>(area.getX()), static_cast<float>(area.getRight()));
    }
    if (shown_.refusal.isNotEmpty())
    {
        const auto reason = getLocalBounds()
                                .reduced(spacing::MD, 0)
                                .withTrimmedBottom(spacing::MD)
                                .removeFromBottom(stand::REASON_ROW);
        g.setColour(juce::Colour(colours::TEXT_DIM));
        g.setFont(Typefaces::get().body(typography::CAPTION));
        g.drawFittedText(shown_.refusal, reason, juce::Justification::topLeft, 2, 1.0f);
    }
}

void PlayerCard::mouseUp(const juce::MouseEvent& event)
{
    if (event.mouseWasDraggedSinceMouseDown() || event.getNumberOfClicks() > 1)
        return;
    if (const auto row = row_at(event.getEventRelativeTo(this).getPosition().y); row && on_pick)
        on_pick(*row);
}
} // namespace grms::ui
