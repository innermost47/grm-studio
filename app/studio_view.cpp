// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "app/studio_view.hpp"

#include <algorithm>
#include <optional>
#include <utility>
#include <vector>

#include "constants/ui/colours.hpp"
#include "constants/ui/conductor.hpp"
#include "constants/ui/room_view.hpp"
#include "constants/ui/sizes.hpp"
#include "constants/ui/studio_layout.hpp"
#include "models/section.hpp"
#include "session/conductor/conductor_editor.hpp"
#include "session/conductor/song_compiler.hpp"

namespace grms::ui
{
StudioView::StudioView(StudioAudio& audio)
    : audio_(audio), top_bar_(audio), room_(audio), conductor_(audio), panel_(audio), roll_panel_(audio)
{
    addAndMakeVisible(top_bar_);
    addAndMakeVisible(room_);
    addAndMakeVisible(conductor_);
    addAndMakeVisible(panel_);
    addAndMakeVisible(split_);
    split_.on_start = [this] { dragged_from_ = conductor_height_; };
    split_.on_drag = [this](int dy) { set_conductor_height(dragged_from_ - dy); };
    addChildComponent(roll_panel_);
    top_bar_.on_settings = [this] { open_settings(); };
    room_.on_moved = [this] { panel_.refresh(); };
    room_.on_open = [this](std::size_t instrument) { open_instrument(instrument); };
    room_.on_depth = [this](double depth) { show_depth(depth); };
    conductor_.strip().on_compose = [this](std::size_t instrument, int section, int variant) {
        compose(instrument, section, variant);
    };
    conductor_.strip().on_changed = [this] { roll_panel_.refresh(); };
    roll_panel_.on_changed = [this] { conductor_.refresh(); };
    roll_panel_.on_history = [this](bool again) { again ? redo() : undo(); };
    roll_panel_.on_leave = [this] {
        conductor_.strip().set_composing(std::nullopt);
        conductor_.refresh();
        room_.surface();
        grabKeyboardFocus();
    };
    setWantsKeyboardFocus(true);
}

void StudioView::compose(std::size_t instrument, int section, int variant)
{
    StudioSession* session = audio_.session();
    if (session == nullptr || instrument >= session->setup().project.hand_pans.size())
        return;
    roll_panel_.compose(instrument, section, variant);
    conductor_.strip().set_composing(instrument);
    conductor_.refresh();
    room_.dive(instrument);
}

void StudioView::open_instrument(std::size_t instrument)
{
    StudioSession* session = audio_.session();
    if (session == nullptr || instrument >= session->setup().project.hand_pans.size())
        return;
    Conductor c = session->setup().project.conductor;
    if (c.sections.empty())
    {
        Section first;
        first.name = ConductorEditor::next_name(c);
        first.bars = conductor::SECTION_BARS_DEFAULT;
        ConductorEditor::add(c, first);
        session->set_conductor(c);
    }
    // the card playing, else the one selected, else the first
    const Conductor played = session->played_conductor();
    const std::vector<SectionSpan> spans = SongCompiler::spans(played);
    int section = session->transport().shown_playing()
                      ? SongCompiler::section_at(spans, SongCompiler::song_place(played, spans,
                                                                                 session->transport().shown_beat()))
                      : -1;
    if (section < 0)
        section = std::max(0, c.selected_first);
    conductor_.strip().compose_row(section, instrument);
}

void StudioView::show_depth(double depth)
{
    const double shown = std::clamp((depth - room_view::DIVE_FADE_FROM) / (1.0 - room_view::DIVE_FADE_FROM), 0.0, 1.0);
    roll_panel_.setAlpha(static_cast<float>(shown));
    roll_panel_.setOpaque(shown >= 1.0); // the room behind it no longer drawn
    roll_panel_.setVisible(shown > 0.0);
    if (shown >= 1.0)
        roll_panel_.roll().grabKeyboardFocus();
}

void StudioView::set_conductor_height(int height)
{
    conductor_height_ = std::max(conductor::PANEL_MIN, height);
    resized();
}

void StudioView::refresh()
{
    room_.refresh();
    conductor_.refresh();
    panel_.refresh();
    roll_panel_.refresh();
    top_bar_.repaint();
}

void StudioView::advance(double seconds)
{
    top_bar_.advance(seconds);
    room_.advance(seconds);
    roll_panel_.roll().advance(seconds);
    conductor_.advance(seconds);
    panel_.advance(seconds);
}

void StudioView::paint(juce::Graphics& g) { g.fillAll(juce::Colour(colours::WINDOW)); }

void StudioView::resized()
{
    auto area = getLocalBounds();
    top_bar_.setBounds(area.removeFromTop(TopBar::preferred_height()));
    panel_.setBounds(area.removeFromRight(layout::SIDE_COLUMN));
    const int most = std::max(conductor::PANEL_MIN, area.getHeight() - layout::ROOM_MIN);
    conductor_.setBounds(area.removeFromBottom(std::clamp(conductor_height_, conductor::PANEL_MIN, most)));
    split_.setBounds(conductor_.getBounds().withHeight(layout::SPLIT_HANDLE).translated(0, -layout::SPLIT_HANDLE / 2));
    split_.toFront(false); // over the room and over the roll
    room_.setBounds(area);
    roll_panel_.setBounds(area);
    if (settings_ != nullptr)
        settings_->setBounds(getLocalBounds());
    if (asked_ != nullptr)
        asked_->setBounds(getLocalBounds());
}

bool StudioView::undo()
{
    StudioSession* session = audio_.session();
    if (session == nullptr || !session->undo())
        return false;
    refresh();
    return true;
}

bool StudioView::redo()
{
    StudioSession* session = audio_.session();
    if (session == nullptr || !session->redo())
        return false;
    refresh();
    return true;
}

bool StudioView::edit_cards(const juce::KeyPress& key)
{
    StudioSession* session = audio_.session();
    if (session == nullptr)
        return false;
    const auto command = juce::ModifierKeys::commandModifier, shift = juce::ModifierKeys::shiftModifier;
    if (key == juce::KeyPress('c', command, 0))
        return cards_.copy(session->setup().project.conductor);
    bool done = false;
    const auto change = [&](const std::function<bool(Composition&)>& edit) {
        conductor_.strip().edit_composition([&](Composition& c) { done = edit(c); });
    };
    if (key == juce::KeyPress('x', command, 0))
        change([this](Composition& c) { return cards_.cut(c.conductor); });
    else if (key == juce::KeyPress('v', command, 0))
        change([this](Composition& c) { return cards_.paste(c); });
    else if (key == juce::KeyPress('d', command, 0))
        change([](Composition& c) { return CardClipboard::duplicate(c.conductor); });
    else if (key == juce::KeyPress('d', command | shift, 0))
        change([](Composition& c) { return CardClipboard::clone(c); });
    else if (key == juce::KeyPress(juce::KeyPress::deleteKey) || key == juce::KeyPress(juce::KeyPress::backspaceKey))
        change([](Composition& c) { return CardClipboard::remove(c.conductor); });
    else
        return false;
    return done;
}

bool StudioView::keyPressed(const juce::KeyPress& key)
{
    if (edit_cards(key))
        return true;
    StudioSession* session = audio_.session();
    const juce::juce_wchar c = key.getTextCharacter();
    if (session == nullptr || session->setup().project.hand_pans.empty() || c < '1' || c > '9')
        return false;
    const auto field = static_cast<std::size_t>(c - '1');
    const std::vector<int>& notes = session->setup().project.hand_pans.front().settings.notes;
    if (field >= notes.size())
        return false;
    audio_.play(0, notes[field], room_view::STRIKE_VELOCITY);
    return true;
}

void StudioView::open_settings()
{
    device_selector_ = std::make_unique<juce::AudioDeviceSelectorComponent>(audio_.devices(), 0, 0, 2, 2, true,
                                                                            false, true, false);
    settings_ = std::make_unique<Modal>("Sound card", *device_selector_, layout::SETTINGS_HEIGHT);
    // closed after the click that asks it has returned (the modal's button is inside it)
    settings_->on_close = [this] {
        juce::MessageManager::callAsync([view = juce::Component::SafePointer<StudioView>(this)] {
            if (view != nullptr)
                view->close_settings();
        });
    };
    addAndMakeVisible(*settings_);
    settings_->setBounds(getLocalBounds());
}

void StudioView::ask(const juce::String& title, const juce::String& message, const juce::StringArray& answers,
                     std::function<void(int)> answered)
{
    if (asked_ != nullptr)
        answer(-1);
    answered_ = std::move(answered);
    question_ = std::make_unique<ChoiceDialog>(message, answers);
    const int width = dimensions::MODAL_WIDTH - dimensions::MODAL_SIDE - 2 * dimensions::MODAL_PADDING;
    asked_ = std::make_unique<Modal>(title, *question_, question_->preferred_height(width));
    // answered after the click has returned (its button is inside what goes), only once, and only this question
    const auto later = [view = juce::Component::SafePointer<StudioView>(this), asked = ++asked_count_](int answer) {
        juce::MessageManager::callAsync([view, asked, answer] {
            if (view != nullptr && view->asked_count_ == asked)
                view->answer(answer);
        });
    };
    question_->on_answer = later;
    asked_->on_close = [later] { later(-1); };
    addAndMakeVisible(*asked_);
    asked_->setBounds(getLocalBounds());
}

void StudioView::answer(int answer)
{
    if (asked_ == nullptr)
        return;
    asked_.reset();
    question_.reset();
    grabKeyboardFocus();
    if (const std::function<void(int)> answered = std::exchange(answered_, {}))
        answered(answer);
}

void StudioView::close_settings()
{
    settings_.reset();
    device_selector_.reset();
    grabKeyboardFocus();
}
} // namespace grms::ui
