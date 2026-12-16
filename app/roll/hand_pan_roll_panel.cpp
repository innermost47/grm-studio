// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "app/roll/hand_pan_roll_panel.hpp"

#include <algorithm>
#include <vector>

#include "constants/ui/colours.hpp"
#include "constants/ui/roll.hpp"
#include "constants/ui/sizes.hpp"
#include "models/ghost_note.hpp"
#include "models/listening.hpp"
#include "models/section.hpp"

namespace grms::ui
{
HandPanRollPanel::HandPanRollPanel(StudioAudio& audio)
    : audio_(audio), header_(audio), roll_(audio), navigator_(audio)
{
    addAndMakeVisible(header_);
    addAndMakeVisible(roll_);
    addAndMakeVisible(toolbar_);
    header_.on_back = [this] { leave(); };
    header_.on_part = [this](int part) { show_part(part); };
    header_.on_solo = [this](bool solo) {
        solo_ = solo;
        listen();
    };
    header_.on_change = [this](const std::function<void(handpan::Pattern&)>& edit) { roll_.change(edit); };
    header_.on_changed = [this] { told(); };
    roll_.on_leave = [this] { leave(); };
    roll_.on_changed = [this] {
        show_header();
        told();
    };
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

void HandPanRollPanel::compose(std::size_t instrument, int section, int variant)
{
    StudioSession* session = audio_.session();
    if (session == nullptr || instrument >= session->setup().project.hand_pans.size() || section < 0 ||
        section >= static_cast<int>(session->setup().project.conductor.sections.size()))
        return;
    instrument_ = instrument;
    section_ = section;
    variant_ = std::clamp(variant, 0, session->setup().project.conductor.sections[static_cast<std::size_t>(section)].variant_count() - 1);
    listen();
    show_part(session->setup().project.conductor.sections[static_cast<std::size_t>(section)].part_of(instrument, variant_));
    show_ghosts();
    roll_.grabKeyboardFocus();
}

void HandPanRollPanel::leave()
{
    section_ = Listening::PIECE;
    if (StudioSession* session = audio_.session())
        session->listen({});
    if (on_leave)
        on_leave();
}

void HandPanRollPanel::refresh()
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
    if (part != roll_.part())
        roll_.show(instrument_, part);
    show_header();
    show_ghosts();
}

void HandPanRollPanel::show_ghosts()
{
    StudioSession* session = audio_.session();
    if (session == nullptr || section_ < 0)
        return;
    std::vector<GhostNote> others = session->ghost_notes(section_, variant_);
    std::erase_if(others, [&](const GhostNote& note) { return !session->ghost_shown(instrument_, note.instrument); });
    roll_.set_ghosts(std::move(others));
    navigator_.show(instrument_, section_, variant_);
}

void HandPanRollPanel::listen()
{
    if (StudioSession* session = audio_.session())
        session->listen({section_, solo_ ? static_cast<int>(instrument_) : Listening::TUTTI, variant_});
}

void HandPanRollPanel::show_part(int part)
{
    roll_.show(instrument_, part);
    show_header();
}

void HandPanRollPanel::show_header() { header_.show(instrument_, section_, variant_, roll_.part(), solo_); }

void HandPanRollPanel::told()
{
    if (on_changed)
        on_changed();
}

void HandPanRollPanel::command(RollToolbar::Command command)
{
    switch (command)
    {
    case RollToolbar::select_all:
        roll_.select_all();
        break;
    case RollToolbar::copy:
        roll_.copy();
        break;
    case RollToolbar::paste:
        roll_.paste();
        break;
    case RollToolbar::clone:
        roll_.clone();
        break;
    case RollToolbar::clear:
        roll_.clear();
        break;
    case RollToolbar::undo:
    case RollToolbar::redo:
        if (on_history)
            on_history(command == RollToolbar::redo);
        break;
    case RollToolbar::count:
        break;
    }
}

void HandPanRollPanel::paint(juce::Graphics& g)
{
    g.fillAll(juce::Colour(colours::PANEL));
    g.setColour(juce::Colour(colours::LINE)); // the navigator's edge
    g.drawVerticalLine(navigation_.getRight(), static_cast<float>(navigation_.getY()),
                       static_cast<float>(navigation_.getBottom()));
}

void HandPanRollPanel::resized()
{
    juce::Rectangle<int> area = getLocalBounds();
    header_.setBounds(area.removeFromTop(roll::HEADER_HEIGHT));
    const juce::Rectangle<int> footer = area.removeFromBottom(roll::FOOTER);
    const int width = std::min(RollToolbar::preferred_width(), footer.getWidth());
    toolbar_.setBounds(footer.withSizeKeepingCentre(width, dimensions::BUTTON_HEIGHT));
    navigation_.setBounds(area.removeFromLeft(roll::NAVIGATOR));
    navigator_.setSize(roll::NAVIGATOR - spacing::MD, navigator_.preferred_height());
    roll_.setBounds(area.reduced(spacing::XL, 0));
}
} // namespace grms::ui
