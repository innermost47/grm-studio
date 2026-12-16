// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "app/studio_application.hpp"

#include <algorithm>
#include <thread>
#include <utility>

#include "constants/handpan/scales.hpp"
#include "constants/project.hpp"
#include "constants/ui/commands.hpp"
#include "constants/session.hpp"
#include "constants/ui/conductor.hpp"
#include "constants/ui/preferences.hpp"
#include "models/section.hpp"
#include "models/room_finish.hpp"
#include "scene/room/room_finishes.hpp"
#include "session/players/stand_installer.hpp"
#include "session/players/stand_names.hpp"
#include "constants/catalogue.hpp"

namespace grms::ui
{
StudioSetup StudioApplication::first_setup()
{
    StudioSetup setup;
    setup.project.room_name = session::FIRST_ROOM_NAME;
    setup.project.room = RoomFinishes::finished(session::FIRST_ROOM_SIZE, RoomFinish::studio);
    // half the hardware threads (the other half are their twins on the same cores), eight at most
    setup.threads = std::clamp<std::size_t>(std::thread::hardware_concurrency() / 2, 1, session::THREADS_MAX);
    setup.project.listener = session::FIRST_LISTENER;
    Player& player = setup.project.players[0];
    player.name = StandNames::player(0);
    player.place = session::FIRST_PLAYER;
    handpan::PlacedHandPan pan;
    pan.name = StandNames::instrument(catalogue::HAND_PAN, 0);
    pan.settings.notes.assign(handpan::D_KURD.begin(), handpan::D_KURD.end());
    const Installed installed = StandInstaller::install(player, catalogue::HAND_PAN, 0);
    pan.pose = installed.pose;
    pan.settings.on_lap = installed.on_body;
    setup.project.hand_pans.push_back(pan);
    Section first; // one card to start from
    first.name = "A";
    first.bars = conductor::SECTION_BARS_DEFAULT;
    setup.project.conductor.sections.push_back(first);
    return setup;
}

void StudioApplication::initialise(const juce::String& command_line)
{
    preferences_ = std::make_unique<StudioPreferences>(StudioPreferences::user_file());
    look_ = std::make_unique<StudioLookAndFeel>();
    juce::LookAndFeel::setDefaultLookAndFeel(look_.get());
    const StudioSetup first = first_setup();
    audio_ = std::make_unique<StudioAudio>(first);
    window_ = std::make_unique<StudioWindow>(*audio_, preferences_->window_state());
    if (const int height = preferences_->height(preferences::CONDUCTOR_HEIGHT); height > 0)
        window_->view().set_conductor_height(height);
    if (const int height = preferences_->height(preferences::PLAYERS_HEIGHT); height > 0)
        window_->view().set_players_height(height);
    document_ = std::make_unique<ProjectDocument>(
        *audio_, *preferences_, first.project,
        [this](const juce::String& title, const juce::String& message, const juce::StringArray& answers,
               std::function<void(int)> answered) {
            window_->view().ask(title, message, answers, std::move(answered));
        },
        [this](bool save, const juce::File& near, std::function<void(const juce::File&)> chosen) {
            choose(save, near, std::move(chosen));
        });
    audio_->on_session = [this] {
        const bool begun = document_->session_opened();
        window_->view().session_opened();
        // a project begun (New, or the studio's first one when none is left to reopen): its room built first
        // (Anthony, 16/12/2026); a project opened from a file has its own
        if (begun || std::exchange(first_room_, false))
            window_->view().build_room();
        else if (document_->file() != juce::File())
            window_->view().close_room();
    };
    commands_.registerAllCommandsForTarget(this);
    window_->addKeyListener(commands_.getKeyMappings());
    menu_ = std::make_unique<StudioMenu>(commands_, *document_);
    document_->on_changed = [this] { menu_->menuItemsChanged(); };
    window_->show(*menu_, [this] {
        return document_->name() + (document_->modified() ? "*" : "") + " - " + getApplicationName();
    });

    // the project named, else the one the studio was left on, if it is still there
    juce::File project = named_project(command_line);
    if (project == juce::File() && document_->recent().getNumFiles() > 0)
        project = document_->recent().getFile(0);
    if (project.existsAsFile())
        document_->open(project);
    else
        first_room_ = true;
}

void StudioApplication::shutdown()
{
    if (window_ != nullptr)
    {
        preferences_->set_window_state(window_->getWindowStateAsString());
        preferences_->set_height(preferences::CONDUCTOR_HEIGHT, window_->view().conductor_height());
        preferences_->set_height(preferences::PLAYERS_HEIGHT, window_->view().players_height());
    }
    window_.reset();
    menu_.reset();
    document_.reset();
    chooser_.reset();
    audio_.reset();
    juce::LookAndFeel::setDefaultLookAndFeel(nullptr);
    look_.reset();
    preferences_.reset();
}

void StudioApplication::systemRequestedQuit()
{
    if (document_ == nullptr)
    {
        quit();
        return;
    }
    document_->close_then([] { quit(); });
}

void StudioApplication::anotherInstanceStarted(const juce::String& command_line)
{
    if (const juce::File project = named_project(command_line); project.existsAsFile() && document_ != nullptr)
        document_->open(project);
}

juce::File StudioApplication::named_project(const juce::String& command_line)
{
    const juce::String named = command_line.trim().unquoted();
    if (named.isEmpty() || !juce::File::isAbsolutePath(named))
        return {};
    return juce::File(named);
}

void StudioApplication::choose(bool save, const juce::File& near, std::function<void(const juce::File&)> chosen)
{
    chooser_ = std::make_unique<juce::FileChooser>(save ? "Save the project" : "Open a project", near,
                                                   juce::String("*") + project::EXTENSION);
    const int flags = juce::FileBrowserComponent::canSelectFiles |
                      (save ? juce::FileBrowserComponent::saveMode | juce::FileBrowserComponent::warnAboutOverwriting
                            : juce::FileBrowserComponent::openMode);
    chooser_->launchAsync(flags, [chosen = std::move(chosen)](const juce::FileChooser& chooser) {
        chosen(chooser.getResult());
    });
}

void StudioApplication::getAllCommands(juce::Array<juce::CommandID>& all)
{
    juce::JUCEApplication::getAllCommands(all);
    all.addArray({commands::NEW_PROJECT, commands::OPEN_PROJECT, commands::SAVE_PROJECT, commands::SAVE_PROJECT_AS,
                  commands::UNDO, commands::REDO, commands::PLAY_STOP});
}

void StudioApplication::getCommandInfo(juce::CommandID command, juce::ApplicationCommandInfo& info)
{
    const auto cmd = juce::ModifierKeys::commandModifier;
    const bool ready = document_ != nullptr && audio_ != nullptr && audio_->session() != nullptr &&
                       !document_->opening();
    switch (command)
    {
    case commands::NEW_PROJECT:
        info.setInfo("New", "A new project", commands::PROJECT_CATEGORY, 0);
        info.addDefaultKeypress('n', cmd);
        info.setActive(ready);
        return;
    case commands::OPEN_PROJECT:
        info.setInfo("Open...", "Open a project", commands::PROJECT_CATEGORY, 0);
        info.addDefaultKeypress('o', cmd);
        info.setActive(ready);
        return;
    case commands::SAVE_PROJECT:
        info.setInfo("Save", "Save the project", commands::PROJECT_CATEGORY, 0);
        info.addDefaultKeypress('s', cmd);
        info.setActive(ready);
        return;
    case commands::SAVE_PROJECT_AS:
        info.setInfo("Save As...", "Save the project in another file", commands::PROJECT_CATEGORY, 0);
        info.addDefaultKeypress('s', cmd | juce::ModifierKeys::shiftModifier);
        info.setActive(ready);
        return;
    case commands::UNDO:
        info.setInfo("Undo", "Undo the last change to what is composed", commands::EDIT_CATEGORY, 0);
        info.addDefaultKeypress('z', cmd);
        info.setActive(ready && audio_->session()->can_undo());
        return;
    case commands::REDO:
        info.setInfo("Redo", "Make the change last undone again", commands::EDIT_CATEGORY, 0);
        info.addDefaultKeypress('y', cmd);
        info.addDefaultKeypress('z', cmd | juce::ModifierKeys::shiftModifier);
        info.setActive(ready && audio_->session()->can_redo());
        return;
    case commands::PLAY_STOP:
        info.setInfo("Play / Stop", "Play the piece, or stop it", commands::TRANSPORT_CATEGORY, 0);
        info.addDefaultKeypress(juce::KeyPress::spaceKey, 0);
        info.setActive(ready);
        return;
    default:
        juce::JUCEApplication::getCommandInfo(command, info);
    }
}

bool StudioApplication::perform(const InvocationInfo& info)
{
    switch (info.commandID)
    {
    case commands::NEW_PROJECT: document_->create(); return true;
    case commands::OPEN_PROJECT: document_->open(); return true;
    case commands::SAVE_PROJECT: document_->save(); return true;
    case commands::SAVE_PROJECT_AS: document_->save_as(); return true;
    case commands::UNDO: window_->view().undo(); return true;
    case commands::REDO: window_->view().redo(); return true;
    case commands::PLAY_STOP: window_->view().play_or_stop(); return true;
    default: return juce::JUCEApplication::perform(info);
    }
}
} // namespace grms::ui
