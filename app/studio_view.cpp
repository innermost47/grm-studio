// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "app/studio_view.hpp"

#include <algorithm>
#include <optional>
#include <utility>
#include <variant>
#include <vector>

#include "app/widgets/instrument_name.hpp"
#include "app/widgets/removal_question.hpp"
#include "constants/ui/colours.hpp"
#include "constants/ui/conductor.hpp"
#include "constants/ui/room_creator.hpp"
#include "constants/ui/room_view.hpp"
#include "constants/ui/sizes.hpp"
#include "constants/ui/stand.hpp"
#include "constants/ui/studio_layout.hpp"
#include "instruments/handpan/handpan_instrument.hpp"
#include "instruments/handpan/scale_finder.hpp"
#include "models/section.hpp"
#include "session/conductor/conductor_editor.hpp"
#include "session/conductor/song_compiler.hpp"

namespace grms::ui
{
StudioView::StudioView(StudioAudio& audio)
    : audio_(audio), top_bar_(audio), room_(audio), conductor_(audio), stand_(audio), panel_(audio), roll_panel_(audio)
{
    addAndMakeVisible(top_bar_);
    addAndMakeVisible(room_);
    addAndMakeVisible(conductor_);
    addAndMakeVisible(stand_);
    addAndMakeVisible(panel_);
    stand_.on_changed = [this] { refresh(); };
    // the instrument picked, the same everywhere: picked on a player's card, in the room or on a card's row
    stand_.on_pick = [this](std::size_t instrument) { show_picked(instrument); };
    room_.on_pick = [this](std::size_t instrument) { stand_.pick(instrument); };
    conductor_.strip().on_pick = [this](std::size_t instrument) { stand_.pick(instrument); };
    panel_.on_changed = [this] { refresh(); };
    addAndMakeVisible(split_);
    split_.on_start = [this] { dragged_from_ = conductor_height_; };
    split_.on_drag = [this](int dy) { set_conductor_height(dragged_from_ - dy); };
    addAndMakeVisible(stand_split_);
    stand_split_.on_start = [this] { dragged_from_ = players_height_; };
    stand_split_.on_drag = [this](int dy) { set_players_height(dragged_from_ + dy); };
    addChildComponent(roll_panel_);
    top_bar_.on_settings = [this] { open_settings(); };
    top_bar_.on_room = [this] { build_room(); };
    room_.on_moved = [this] {
        panel_.refresh();
        stand_.refresh();
    };
    room_.on_open = [this](std::size_t instrument) { open_instrument(instrument); };
    room_.on_depth = [this](double depth) { show_depth(depth); };
    conductor_.strip().on_compose = [this](std::size_t instrument, int section, int variant) {
        compose(instrument, section, variant);
    };
    conductor_.strip().on_changed = [this] {
        roll_panel_.refresh();
        conductor_.master().refresh();
    };
    roll_panel_.on_changed = [this] { conductor_.refresh(); };
    roll_panel_.on_history = [this](bool again) { again ? redo() : undo(); };
    roll_panel_.on_compose = [this](std::size_t instrument, int section, int variant) {
        compose(instrument, section, variant);
    };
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
    if (session == nullptr || session->hand_pan_body(instrument) == nullptr) // the hand pan roll
        return;
    roll_panel_.compose(instrument, section, variant);
    stand_.pick(instrument); // the instrument composed is the one picked everywhere
    conductor_.strip().set_composing(instrument);
    conductor_.refresh();
    room_.dive(instrument);
}

void StudioView::open_instrument(std::size_t instrument)
{
    StudioSession* session = audio_.session();
    if (session == nullptr || session->hand_pan_body(instrument) == nullptr) // the hand pan roll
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

void StudioView::set_players_height(int height)
{
    players_height_ = std::max(stand::PLAYERS_MIN, height);
    resized();
}

void StudioView::show_picked(std::size_t instrument)
{
    panel_.pick(instrument);
    room_.set_picked(instrument);
    conductor_.set_picked(instrument);
}

void StudioView::refresh()
{
    room_.refresh();
    conductor_.refresh();
    stand_.refresh();
    show_picked(stand_.picked());
    roll_panel_.refresh();
    if (creator_ != nullptr) // the room as it now is (undone, redone)
        creator_->refresh();
    top_bar_.repaint();
}

void StudioView::settle()
{
    if (room_built_)
        close_room();
}

void StudioView::advance(double seconds)
{
    settle();
    top_bar_.advance(seconds);
    room_.advance(seconds);
    roll_panel_.roll().advance(seconds);
    conductor_.advance(seconds);
    panel_.advance(seconds);
}

void StudioView::paint(juce::Graphics& g)
{
    g.fillAll(juce::Colour(colours::WINDOW));
    g.setColour(juce::Colour(colours::LINE));
    g.drawVerticalLine(stand_.getX(), static_cast<float>(stand_.getY()), static_cast<float>(stand_.getBottom()));
}

void StudioView::resized()
{
    auto area = getLocalBounds();
    top_bar_.setBounds(area.removeFromTop(TopBar::preferred_height()));
    auto column = area.removeFromRight(layout::SIDE_COLUMN);
    const int players_most = std::max(stand::PLAYERS_MIN, column.getHeight() - stand::PICKED_MIN);
    stand_.setBounds(column.removeFromTop(std::clamp(players_height_, stand::PLAYERS_MIN, players_most)));
    panel_.setBounds(column);
    stand_split_.setBounds(
        panel_.getBounds().withHeight(layout::SPLIT_HANDLE).translated(0, -layout::SPLIT_HANDLE / 2));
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
    if (choosing_ != nullptr)
        choosing_->setBounds(getLocalBounds());
    if (building_ != nullptr)
        building_->setBounds(getLocalBounds());
}

bool StudioView::undo()
{
    if (asked_ != nullptr) // a removal asked no longer asks about what is shown
        answer(-1);
    StudioSession* session = audio_.session();
    if (session == nullptr || !session->undo())
        return false;
    refresh();
    return true;
}

void StudioView::play_or_stop()
{
    if (StudioSession* session = audio_.session())
    {
        Transport& transport = session->transport();
        transport.shown_playing() ? transport.stop() : transport.play();
    }
}

bool StudioView::redo()
{
    if (asked_ != nullptr)
        answer(-1);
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
    {
        const Conductor& conductor = session->setup().project.conductor;
        if (conductor.selected_first < 0)
            return false;
        const int count = conductor.selected_last - conductor.selected_first + 1;
        RemovalQuestion::ask(*this,
                             count == 1 ? "Remove the card " +
                                              juce::String(conductor.sections[static_cast<std::size_t>(
                                                  conductor.selected_first)].name) + "?"
                                        : "Remove the " + juce::String(count) + " cards selected?",
                             [this] {
                                 conductor_.strip().edit_composition(
                                     [](Composition& c) { CardClipboard::remove(c.conductor); });
                             });
        return true;
    }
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
    const handpan::HandPanBody* first = session != nullptr ? session->hand_pan_body(0) : nullptr;
    if (first == nullptr || c < '1' || c > '9')
        return false;
    const auto field = static_cast<std::size_t>(c - '1');
    const std::vector<int>& notes = first->settings.notes;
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

void StudioView::session_opened()
{
    refresh();
    const StudioSession* session = audio_.session();
    if (session == nullptr)
        return;
    for (std::size_t i = 0; i < session->setup().project.instruments.size(); ++i)
        if (!session->loaded(i) && !session->left_out(i))
        {
            choose_loaded();
            return;
        }
}

void StudioView::choose_loaded()
{
    StudioSession* session = audio_.session();
    if (session == nullptr)
        return;
    close_chooser();
    const StudioProject& project = session->setup().project;
    std::vector<LoadChooser::Entry> entries;
    for (std::size_t i = 0; i < project.instruments.size(); ++i)
    {
        const PlacedInstrument& instrument = project.instruments[i];
        const std::size_t points = StudioSession::points_of(instrument.body);
        const handpan::HandPanBody* pan = std::get_if<handpan::HandPanBody>(&instrument.body);
        const std::string scale = pan != nullptr ? handpan::ScaleFinder::name(pan->settings.notes) : "";
        const std::string described = pan == nullptr ? InstrumentName::described(instrument.body)
                                      : scale.empty() ? std::string("custom scale")
                                                      : scale;
        LoadCard::Shown shown{instrument.name, juce::String::fromUTF8(described.c_str()),
                              project.players.at(instrument.player).name, static_cast<int>(points),
                              session->load(points) - session->load(0)};
        // a hand pan's picture from its model, solved here when the machine does not play it
        std::optional<handpan::SoundModel> sound;
        if (pan != nullptr)
        {
            const auto model = session->hand_pan(i);
            sound = model != nullptr ? model->sound()
                                     : handpan::HandpanInstrument::solve(pan->settings, session->setup().sample_rate)
                                           .sound();
        }
        entries.push_back({std::move(shown), std::move(sound), session->loaded(i)});
    }
    chooser_ = std::make_unique<LoadChooser>(std::move(entries),
                                             [session](std::size_t points) { return session->load(points); });
    chooser_->on_play = [this, session](const std::vector<bool>& played) {
        session->choose_loaded(played);
        refresh();
        // closed after the click has returned (its button is inside what goes)
        juce::MessageManager::callAsync([view = juce::Component::SafePointer<StudioView>(this)] {
            if (view != nullptr)
                view->close_chooser();
        });
    };
    choosing_ = std::make_unique<Modal>("The machine plays part of this project", *chooser_, chooser_->preferred_height());
    choosing_->on_close = [this] {
        juce::MessageManager::callAsync([view = juce::Component::SafePointer<StudioView>(this)] {
            if (view != nullptr)
                view->close_chooser();
        });
    };
    addAndMakeVisible(*choosing_);
    choosing_->setBounds(getLocalBounds());
}

void StudioView::build_room()
{
    if (building_ != nullptr)
        return;
    creator_ = std::make_unique<RoomCreator>(audio_);
    creator_->on_changed = [this] {
        refresh();
        top_bar_.repaint();
    };
    // a draft: composing in the room keeps it as one step, the cross drops it (Anthony, 16/12/2026); closed at the next
    // vertical blank, once the click that asks it has returned (its button is inside what goes)
    if (StudioSession* session = audio_.session())
        session->begin_draft();
    const auto close = [this](bool keep) {
        if (StudioSession* session = audio_.session())
        {
            if (keep)
                session->keep_draft();
            else if (session->drop_draft())
                refresh();
        }
        room_built_ = true;
    };
    creator_->on_done = [close] { close(true); };
    building_ = std::make_unique<Modal>("Build the room", *creator_, room_creator::CONTENT_HEIGHT, room_creator::WIDTH);
    building_->on_close = [close] { close(false); };
    addAndMakeVisible(*building_);
    building_->setBounds(getLocalBounds());
}

void StudioView::close_room()
{
    room_built_ = false;
    building_.reset();
    creator_.reset();
    grabKeyboardFocus();
}

void StudioView::close_chooser()
{
    choosing_.reset();
    chooser_.reset();
    grabKeyboardFocus();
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
