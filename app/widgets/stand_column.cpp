// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "app/widgets/stand_column.hpp"

#include <algorithm>
#include <string>
#include <vector>

#include "app/style/typefaces.hpp"
#include "app/widgets/admission_text.hpp"
#include "app/widgets/instrument_name.hpp"
#include "app/widgets/new_instruments.hpp"
#include "constants/ui/colours.hpp"
#include "constants/ui/sizes.hpp"
#include "constants/ui/stand.hpp"
#include "constants/ui/typography.hpp"
#include "instruments/handpan/scale_finder.hpp"
#include "modules/instruments/instrument_bodies.hpp"

namespace grms::ui
{
namespace
{
juce::String scale_of(const std::vector<int>& notes)
{
    const std::string found = handpan::ScaleFinder::name(notes);
    return found.empty() ? juce::String("custom scale") : juce::String(found);
}

juce::String posture_of(Posture posture) { return posture == Posture::seated ? "seated" : "standing"; }
} // namespace

StandColumn::StandColumn(StudioAudio& audio) : audio_(audio), add_player_("+  Player")
{
    view_.setViewedComponent(&content_, false);
    view_.setScrollBarsShown(true, false);
    view_.setScrollBarThickness(spacing::SM);
    addAndMakeVisible(view_);
    content_.addAndMakeVisible(add_player_);
    add_player_.setTooltip("Add a player beside the others");
    add_player_.onClick = [this] {
        if (StudioSession* session = audio_.session())
        {
            session->add_player();
            changed();
        }
    };
}

void StandColumn::pick(std::size_t instrument)
{
    picked_ = instrument;
    refresh();
    if (on_pick)
        on_pick(picked_);
}

std::optional<std::size_t> StandColumn::instrument_of(std::size_t player, std::size_t row) const
{
    const StudioSession* session = audio_.session();
    if (session == nullptr)
        return std::nullopt;
    std::size_t seen = 0;
    const auto& pans = session->setup().project.instruments;
    for (std::size_t i = 0; i < pans.size(); ++i)
        if (pans[i].player == player && seen++ == row)
            return i;
    return std::nullopt;
}

void StandColumn::changed()
{
    if (on_changed)
        on_changed();
    else
        refresh();
}

void StandColumn::wire(std::size_t player)
{
    PlayerCard& card = *cards_[player];
    card.on_rename = [this, player](const juce::String& name) {
        if (StudioSession* session = audio_.session())
        {
            session->rename_player(player, name.toStdString());
            changed();
        }
    };
    card.on_posture = [this, player](int) { // two choices: any step is the other one
        if (StudioSession* session = audio_.session())
        {
            const Posture now = session->setup().project.players.at(player).posture;
            session->set_posture(player, now == Posture::seated ? Posture::standing : Posture::seated);
            changed();
        }
    };
    card.on_stand = [this, player](int step) {
        StudioSession* session = audio_.session();
        if (session != nullptr && session->raise_stand(player, step * stand::HEIGHT_STEP) != 0.0)
            changed();
    };
    card.on_remove = [this, player] {
        if (StudioSession* session = audio_.session(); session != nullptr && session->remove_player(player))
            changed();
    };
    card.on_add = [this, player](std::size_t offer) {
        StudioSession* session = audio_.session();
        if (session != nullptr && offer < NewInstruments::offered().size())
            if (const auto added = session->add_instrument(player, NewInstruments::offered()[offer]))
            {
                picked_ = *added;
                changed();
                if (on_pick)
                    on_pick(picked_);
            }
    };
    card.on_pick = [this, player](std::size_t row) {
        if (const auto instrument = instrument_of(player, row))
            pick(*instrument);
    };
    card.on_remove_instrument = [this, player](std::size_t row) {
        StudioSession* session = audio_.session();
        const auto instrument = instrument_of(player, row);
        if (session == nullptr || !instrument)
            return;
        session->remove_instrument(*instrument);
        if (picked_ > *instrument || picked_ >= session->setup().project.instruments.size())
            picked_ = picked_ > 0 ? picked_ - 1 : 0;
        changed();
        if (on_pick)
            on_pick(picked_);
    };
    card.on_scale = [this, player](std::size_t row, int step) {
        StudioSession* session = audio_.session();
        const auto instrument = instrument_of(player, row);
        const handpan::HandPanBody* pan =
            session != nullptr && instrument ? session->hand_pan_body(*instrument) : nullptr;
        if (pan == nullptr)
            return;
        const std::optional<std::vector<int>> notes = handpan::ScaleFinder::stepped(pan->settings.notes, step);
        if (!notes)
            return;
        session->set_notes(*instrument, *notes);
        changed();
    };
    card.on_rename_instrument = [this, player](std::size_t row, const juce::String& name) {
        StudioSession* session = audio_.session();
        if (const auto instrument = instrument_of(player, row); session != nullptr && instrument)
        {
            session->rename_instrument(*instrument, name.toStdString());
            changed();
        }
    };
}

void StandColumn::refresh()
{
    StudioSession* session = audio_.session();
    const std::size_t players = session != nullptr ? session->setup().project.players.size() : 0;
    while (cards_.size() > players)
        cards_.pop_back();
    while (cards_.size() < players)
    {
        cards_.push_back(std::make_unique<PlayerCard>());
        content_.addAndMakeVisible(*cards_.back());
        wire(cards_.size() - 1);
    }
    if (session != nullptr)
    {
        const StudioProject& project = session->setup().project;
        picked_ = std::min(picked_, project.instruments.empty() ? 0 : project.instruments.size() - 1);
        for (std::size_t p = 0; p < players; ++p)
        {
            PlayerCard::Shown shown;
            shown.name = project.players[p].name;
            shown.posture = posture_of(project.players[p].posture);
            for (const PlacedInstrument& pan : project.instruments) // its first instrument on a stand
                if (pan.player == p && !InstrumentBodies::on_body(pan.body))
                {
                    shown.stand = "stand " + juce::String(pan.pose.position.z, 2) + " m";
                    break;
                }
            shown.removable = players > 1;
            for (std::size_t i = 0; i < project.instruments.size(); ++i)
                if (project.instruments[i].player == p)
                {
                    const handpan::HandPanBody* pan = session->hand_pan_body(i);
                    shown.rows.push_back(
                        {project.instruments[i].name,
                         pan != nullptr ? scale_of(pan->settings.notes)
                                        : juce::String::fromUTF8(
                                              InstrumentName::described(project.instruments[i].body).c_str()),
                         i == picked_, session->loaded(i), pan != nullptr});
                }
            for (const InstrumentBody& body : NewInstruments::offered())
            {
                const InstrumentKind& kind = InstrumentBodies::kind(body);
                shown.offers.push_back(
                    {kind.name, AdmissionText::of(session->admit(p, kind, StudioSession::points_of(body)), kind,
                                                  session->capacity())});
            }
            cards_[p]->show(std::move(shown));
        }
    }
    lay_out();
    repaint();
}

void StandColumn::lay_out()
{
    const int width = view_.getWidth() - view_.getScrollBarThickness();
    int y = 0;
    for (const std::unique_ptr<PlayerCard>& card : cards_)
    {
        card->setBounds(0, y, width, card->wanted_height());
        y += card->getHeight() + stand::CARD_GAP;
    }
    add_player_.setBounds(0, y, width / 2, dimensions::BUTTON_HEIGHT);
    content_.setSize(width, y + dimensions::BUTTON_HEIGHT);
}

juce::Rectangle<int> StandColumn::inner_bounds() const { return getLocalBounds().reduced(spacing::XXL, spacing::LG); }

void StandColumn::resized()
{
    // the cards within the margins the panel under them keeps, the scroll bar in the right one
    const auto inner = inner_bounds();
    view_.setBounds(inner.withTrimmedTop(stand::HEADING).withRight(inner.getRight() + view_.getScrollBarThickness()));
    lay_out();
}

void StandColumn::paint(juce::Graphics& g)
{
    g.setColour(juce::Colour(colours::TEXT_DIM));
    g.setFont(Typefaces::get().heading(typography::SMALL));
    g.drawText("PLAYERS", inner_bounds().removeFromTop(stand::HEADING), juce::Justification::centredLeft);
}
} // namespace grms::ui
