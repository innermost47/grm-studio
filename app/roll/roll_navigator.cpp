// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "app/roll/roll_navigator.hpp"

#include <algorithm>

#include "app/roll/ghost_painter.hpp"
#include "app/style/icon_library.hpp"
#include "app/style/typefaces.hpp"
#include "constants/ui/colours.hpp"
#include "constants/ui/roll.hpp"
#include "constants/ui/sizes.hpp"
#include "constants/ui/typography.hpp"
#include "session/conductor/variant_editor.hpp"

namespace grms::ui
{
RollNavigator::RollNavigator(StudioAudio& audio) : audio_(audio)
{
    setWantsKeyboardFocus(false);
    setMouseClickGrabsKeyboardFocus(false);
}

void RollNavigator::show(std::size_t instrument, int section, int variant)
{
    instrument_ = instrument;
    section_ = section;
    variant_ = variant;
    rows_.clear();
    if (StudioSession* session = audio_.session())
    {
        const StudioProject& project = session->setup().project;
        rows_.push_back({Kind::heading, "CARDS"});
        for (std::size_t s = 0; s < project.conductor.sections.size(); ++s)
        {
            const Section& card = project.conductor.sections[s];
            rows_.push_back({Kind::card, juce::String::fromUTF8(card.name.c_str()), static_cast<int>(s),
                             card.variant_count()});
        }
        rows_.push_back({Kind::heading, "PLAYERS"});
        for (std::size_t p = 0; p < project.players.size(); ++p)
        {
            rows_.push_back({Kind::player, juce::String::fromUTF8(project.players[p].name.c_str())});
            for (std::size_t i = 0; i < project.instruments.size(); ++i)
                if (project.instruments[i].player == p)
                    rows_.push_back({Kind::instrument, juce::String::fromUTF8(project.instruments[i].name.c_str()), -1,
                                     0, i});
        }
    }
    setSize(getWidth(), preferred_height());
    repaint();
}

float RollNavigator::height_of(int row) const
{
    return static_cast<float>(rows_[static_cast<std::size_t>(row)].kind == Kind::heading ? roll::NAV_HEADING
                                                                                         : roll::NAV_ROW);
}

float RollNavigator::top_of(int row) const
{
    float top = 0.0f;
    for (int r = 0; r < row; ++r)
        top += height_of(r);
    return top;
}

int RollNavigator::preferred_height() const
{
    return static_cast<int>(top_of(static_cast<int>(rows_.size()))) + spacing::MD;
}

int RollNavigator::row_at(float y) const
{
    float top = 0.0f;
    for (std::size_t r = 0; r < rows_.size(); ++r)
    {
        const float bottom = top + height_of(static_cast<int>(r));
        if (y >= top && y < bottom)
            return static_cast<int>(r);
        top = bottom;
    }
    return -1;
}

int RollNavigator::row_of(Kind kind, int section, std::size_t instrument) const
{
    for (std::size_t r = 0; r < rows_.size(); ++r)
        if (rows_[r].kind == kind && (kind != Kind::card || rows_[r].section == section) &&
            (kind != Kind::instrument || rows_[r].instrument == instrument))
            return static_cast<int>(r);
    return -1;
}

juce::Rectangle<float> RollNavigator::letter_area(int row, int variant) const
{
    const int count = rows_[static_cast<std::size_t>(row)].variants;
    const float letter = roll::NAV_LETTER, right = static_cast<float>(getWidth() - spacing::MD);
    return {right - static_cast<float>(count - variant) * (letter + spacing::XS) + spacing::XS,
            top_of(row) + (height_of(row) - letter) / 2.0f, letter, letter};
}

juce::Rectangle<float> RollNavigator::box_area(int row) const
{
    const float box = roll::NAV_CHECK;
    return {static_cast<float>(spacing::LG), top_of(row) + (height_of(row) - box) / 2.0f, box, box};
}

juce::Point<float> RollNavigator::card_point(int section) const
{
    const int row = row_of(Kind::card, section, 0);
    return row < 0 ? juce::Point<float>() : juce::Point<float>(spacing::LG * 2.0f, top_of(row) + height_of(row) / 2.0f);
}

juce::Point<float> RollNavigator::letter_point(int section, int variant) const
{
    const int row = row_of(Kind::card, section, 0);
    return row < 0 ? juce::Point<float>() : letter_area(row, variant).getCentre();
}

juce::Point<float> RollNavigator::instrument_point(std::size_t instrument) const
{
    const int row = row_of(Kind::instrument, -1, instrument);
    return row < 0 ? juce::Point<float>() : box_area(row).getCentre().translated(static_cast<float>(getWidth()) / 2.0f, 0.0f);
}

juce::Point<float> RollNavigator::box_point(std::size_t instrument) const
{
    const int row = row_of(Kind::instrument, -1, instrument);
    return row < 0 ? juce::Point<float>() : box_area(row).getCentre();
}

void RollNavigator::click(juce::Point<float> at)
{
    const int r = row_at(at.y);
    StudioSession* session = audio_.session();
    if (r < 0 || session == nullptr)
        return;
    const Row& row = rows_[static_cast<std::size_t>(r)];
    if (row.kind == Kind::card)
    {
        int variant = row.section == section_ ? variant_ : 0;
        for (int v = 0; v < row.variants; ++v)
            if (letter_area(r, v).contains(at))
                variant = v;
        if (on_compose)
            on_compose(instrument_, row.section, variant);
        return;
    }
    if (row.kind != Kind::instrument)
        return;
    if (row.instrument != instrument_ && box_area(r).expanded(spacing::SM).contains(at))
    {
        session->show_ghost(instrument_, row.instrument, !session->ghost_shown(instrument_, row.instrument));
        repaint();
        if (on_ghosts)
            on_ghosts();
        return;
    }
    if (on_compose)
        on_compose(row.instrument, section_, variant_);
}

void RollNavigator::mouseUp(const juce::MouseEvent& e)
{
    if (!e.mouseWasDraggedSinceMouseDown())
        click(e.position);
}

juce::String RollNavigator::getTooltip()
{
    const juce::Point<float> at = getMouseXYRelative().toFloat();
    const int r = row_at(at.y);
    if (r < 0)
        return {};
    const Row& row = rows_[static_cast<std::size_t>(r)];
    if (row.kind == Kind::card)
        return "Compose this card's part (a letter: that variant)";
    if (row.kind != Kind::instrument)
        return {};
    if (row.instrument == instrument_)
        return "The part composed";
    if (box_area(r).expanded(spacing::SM).contains(at))
        return "Show its notes under the part, or hide them";
    return "Compose its part in this card";
}

void RollNavigator::paint(juce::Graphics& g)
{
    const StudioSession* session = audio_.session();
    const float width = static_cast<float>(getWidth());
    for (std::size_t r = 0; r < rows_.size(); ++r)
    {
        const Row& row = rows_[r];
        const int index = static_cast<int>(r);
        const juce::Rectangle<float> area(0.0f, top_of(index), width, height_of(index));
        auto text = area.reduced(static_cast<float>(spacing::LG), 0.0f);
        switch (row.kind)
        {
        case Kind::heading:
            g.setFont(Typefaces::get().heading(typography::SMALL));
            g.setColour(juce::Colour(colours::TEXT_DIM));
            g.drawText(row.text, text.withTrimmedTop(spacing::MD), juce::Justification::centredLeft, false);
            break;
        case Kind::card:
        {
            const bool composed = row.section == section_;
            if (composed)
            {
                g.setColour(juce::Colour(colours::ACCENT).withAlpha(roll::BADGE_FILL));
                g.fillRect(area);
            }
            g.setFont(Typefaces::get().body(typography::BODY));
            g.setColour(juce::Colour(composed ? colours::ACCENT : colours::TEXT));
            g.drawText(row.text, text.withRight(letter_area(index, 0).getX() - spacing::XS),
                       juce::Justification::centredLeft, true);
            g.setFont(Typefaces::get().strong(typography::CAPTION));
            for (int v = 0; v < row.variants; ++v)
            {
                const juce::Rectangle<float> letter = letter_area(index, v);
                const bool shown = composed && v == variant_;
                g.setColour(juce::Colour(shown ? colours::ACCENT : colours::LINE));
                g.drawRoundedRectangle(letter.reduced(borders::HAIRLINE / 2.0f), borders::CORNER, borders::HAIRLINE);
                g.setColour(juce::Colour(shown ? colours::ACCENT : colours::TEXT_DIM));
                g.drawText(juce::String(VariantEditor::letter(v)), letter, juce::Justification::centred, false);
            }
            break;
        }
        case Kind::player:
            g.setFont(Typefaces::get().strong(typography::CAPTION));
            g.setColour(juce::Colour(colours::TEXT_DIM));
            g.drawText(row.text, text, juce::Justification::centredLeft, true);
            break;
        case Kind::instrument:
        {
            const bool composed = row.instrument == instrument_;
            const juce::Rectangle<float> box = box_area(index);
            if (composed)
                IconLibrary::get().draw(g, Icon::edit, box, juce::Colour(colours::ACCENT));
            else
            {
                const bool ticked = session != nullptr && session->ghost_shown(instrument_, row.instrument);
                g.setColour(juce::Colour(ticked ? colours::ACCENT : colours::TEXT_DIM));
                g.drawRoundedRectangle(box, borders::CORNER / 2.0f, borders::HAIRLINE);
                if (ticked)
                    g.fillRoundedRectangle(box.reduced(roll::NAV_CHECK / 4.0f), borders::CORNER / 4.0f);
            }
            const float dot = roll::NAV_DOT;
            const juce::Rectangle<float> swatch(box.getRight() + spacing::MD, box.getCentreY() - dot / 2.0f, dot, dot);
            if (!composed)
            {
                g.setColour(GhostPainter::colour_of(row.instrument));
                g.drawEllipse(swatch, borders::RING); // a ring, as on the roll
            }
            g.setFont(Typefaces::get().body(typography::BODY));
            g.setColour(juce::Colour(composed ? colours::ACCENT : colours::TEXT));
            g.drawText(row.text, text.withLeft(swatch.getRight() + spacing::MD), juce::Justification::centredLeft,
                       true);
            break;
        }
        }
    }
}
} // namespace grms::ui
