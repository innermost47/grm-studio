// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "app/roll/roll_panel.hpp"

#include <algorithm>
#include <variant>
#include <vector>

#include "constants/ui/colours.hpp"
#include "constants/ui/roll.hpp"
#include "constants/ui/sizes.hpp"
#include "models/ghost_note.hpp"
#include "models/listening.hpp"
#include "models/section.hpp"

namespace grms::ui
{
RollPanel::RollPanel(StudioAudio& audio) : audio_(audio), header_(audio), navigator_(audio)
{
    addAndMakeVisible(header_);
    addAndMakeVisible(toolbar_);
    roll_kind(handpan::HandPanBody{});
    header_.on_back = [this] { leave(); };
    header_.on_part = [this](int part) { show_part(part); };
    header_.on_solo = [this](bool solo) {
        solo_ = solo;
        listen();
    };
    header_.on_changed = [this] { told(); };
    toolbar_.on_command = [this](RollToolbar::Command c) { command(c); };
    navigator_.on_compose = [this](std::size_t instrument, int section, int variant) {
        if (on_compose)
            on_compose(instrument, section, variant);
    };
    navigator_.on_ghosts = [this] { show_ghosts(); };
    navigation_.setViewedComponent(&navigator_, false);
    navigation_.setScrollBarsShown(true, false);
    navigation_.setScrollBarThickness(spacing::MD);
    addAndMakeVisible(navigation_);
}

void RollPanel::roll_kind(const InstrumentBody& body)
{
    const bool pan = std::holds_alternative<handpan::HandPanBody>(body);
    if (roll_ != nullptr && (pan ? hand_pan_roll() != nullptr : didgeridoo_roll() != nullptr))
        return;
    if (pan)
        roll_ = std::make_unique<HandPanRoll>(audio_);
    else
        roll_ = std::make_unique<DidgeridooRoll>(audio_);
    roll_->on_leave = [this] { leave(); };
    roll_->on_changed = [this] {
        show_header();
        told();
    };
    addAndMakeVisible(*roll_);
    for (int c = 0; c < RollToolbar::count; ++c)
    {
        const auto command = static_cast<RollToolbar::Command>(c);
        toolbar_.offer(command, command == RollToolbar::undo || command == RollToolbar::redo || roll_->offers(command));
    }
    resized();
}

void RollPanel::compose(std::size_t instrument, int section, int variant)
{
    StudioSession* session = audio_.session();
    if (session == nullptr || instrument >= session->setup().project.instruments.size() || section < 0 ||
        section >= static_cast<int>(session->setup().project.conductor.sections.size()))
        return;
    roll_kind(session->setup().project.instruments[instrument].body);
    instrument_ = instrument;
    section_ = section;
    variant_ = std::clamp(variant, 0, session->setup().project.conductor.sections[static_cast<std::size_t>(section)].variant_count() - 1);
    listen();
    show_part(session->setup().project.conductor.sections[static_cast<std::size_t>(section)].part_of(instrument, variant_));
    show_ghosts();
    roll_->grabKeyboardFocus();
}

void RollPanel::leave()
{
    section_ = Listening::PIECE;
    if (StudioSession* session = audio_.session())
        session->listen({});
    if (on_leave)
        on_leave();
}

void RollPanel::refresh()
{
    StudioSession* session = audio_.session();
    if (session == nullptr || section_ < 0)
        return;
    const int listened = session->listening().section;
    if (listened < 0 || listened >= static_cast<int>(session->setup().project.conductor.sections.size()))
    {
        leave(); // its card removed
        return;
    }
    section_ = listened; // its card moved
    const Section& composed = session->setup().project.conductor.sections[static_cast<std::size_t>(section_)];
    if (variant_ >= composed.variant_count())
    {
        variant_ = composed.variant_count() - 1; // its variant removed
        listen();
    }
    const int part = composed.part_of(instrument_, variant_);
    if (part != roll_->part())
        roll_->show(instrument_, part);
    show_header();
    show_ghosts();
}

void RollPanel::show_ghosts()
{
    StudioSession* session = audio_.session();
    if (session == nullptr || section_ < 0)
        return;
    std::vector<GhostNote> others = session->ghost_notes(section_, variant_);
    std::erase_if(others, [&](const GhostNote& note) { return !session->ghost_shown(instrument_, note.instrument); });
    roll_->set_ghosts(std::move(others));
    navigator_.show(instrument_, section_, variant_);
}

void RollPanel::listen()
{
    if (StudioSession* session = audio_.session())
        session->listen({section_, solo_ ? static_cast<int>(instrument_) : Listening::TUTTI, variant_});
}

void RollPanel::show_part(int part)
{
    roll_->show(instrument_, part);
    show_header();
}

void RollPanel::show_header() { header_.show(instrument_, section_, variant_, roll_->part(), solo_); }

void RollPanel::told()
{
    if (on_changed)
        on_changed();
}

void RollPanel::command(RollToolbar::Command command)
{
    if (command == RollToolbar::undo || command == RollToolbar::redo)
    {
        if (on_history)
            on_history(command == RollToolbar::redo);
    }
    else if (roll_->offers(command))
        roll_->command(command);
}

void RollPanel::paint(juce::Graphics& g)
{
    g.fillAll(juce::Colour(colours::PANEL));
    g.setColour(juce::Colour(colours::LINE)); // the navigator's edge
    g.drawVerticalLine(navigation_.getRight(), static_cast<float>(navigation_.getY()),
                       static_cast<float>(navigation_.getBottom()));
}

void RollPanel::resized()
{
    juce::Rectangle<int> area = getLocalBounds();
    header_.setBounds(area.removeFromTop(roll::HEADER_HEIGHT));
    const juce::Rectangle<int> footer = area.removeFromBottom(roll::FOOTER);
    const int width = std::min(RollToolbar::preferred_width(), footer.getWidth());
    toolbar_.setBounds(footer.withSizeKeepingCentre(width, dimensions::BUTTON_HEIGHT));
    navigation_.setBounds(area.removeFromLeft(roll::NAVIGATOR));
    navigator_.setSize(roll::NAVIGATOR - spacing::MD, navigator_.preferred_height());
    if (roll_ != nullptr)
        roll_->setBounds(area.reduced(spacing::XL, 0));
}
} // namespace grms::ui
