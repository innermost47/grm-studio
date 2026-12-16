// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// GRM Studio as an application: the studio's look and feel, the sound card and the first session
// (constants/session.hpp: a hand pan in the 8 m studio), the window, as it was left at the last launch, and the
// project it was left on (or the one it is asked to open). Its commands, their usual shortcuts and its menus: a new
// project (Ctrl+N), open (Ctrl+O), save (Ctrl+S), save as (Ctrl+Shift+S), quit (asking first when the project has
// changes), undo (Ctrl+Z), redo (Ctrl+Y, Ctrl+Shift+Z).
#pragma once

#include <memory>

#include <juce_gui_basics/juce_gui_basics.h>

#include "app/audio/studio_audio.hpp"
#include "app/preferences/studio_preferences.hpp"
#include "app/project/project_document.hpp"
#include "app/project/studio_menu.hpp"
#include "app/studio_window.hpp"
#include "app/style/studio_look_and_feel.hpp"
#include "models/studio_setup.hpp"

namespace grms::ui
{
class StudioApplication : public juce::JUCEApplication
{
public:
    const juce::String getApplicationName() override { return "GRM Studio"; }
    const juce::String getApplicationVersion() override { return "0.1.0"; }
    bool moreThanOneInstanceAllowed() override { return false; }

    void initialise(const juce::String& command_line) override;
    void shutdown() override;
    void systemRequestedQuit() override;
    void anotherInstanceStarted(const juce::String& command_line) override;

    void getAllCommands(juce::Array<juce::CommandID>& commands) override;
    void getCommandInfo(juce::CommandID command, juce::ApplicationCommandInfo& info) override;
    bool perform(const InvocationInfo& info) override;

    // the session the studio opens with (the device's rate and block filled in when it starts)
    static StudioSetup first_setup();

private:
    // the project file named on the command line (a project opened from the system), or none
    static juce::File named_project(const juce::String& command_line);
    void choose(bool save, const juce::File& near, std::function<void(const juce::File&)> chosen);

    std::unique_ptr<StudioPreferences> preferences_;
    std::unique_ptr<StudioLookAndFeel> look_;
    std::unique_ptr<StudioAudio> audio_;
    std::unique_ptr<StudioWindow> window_;
    juce::ApplicationCommandManager commands_;
    std::unique_ptr<ProjectDocument> document_;
    std::unique_ptr<StudioMenu> menu_;
    std::unique_ptr<juce::FileChooser> chooser_;
    bool first_room_ = false; // the studio began with a project of its own: its room to build once it plays
};
} // namespace grms::ui
