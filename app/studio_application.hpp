// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// GRM Studio as an application: the studio's look and feel, the sound card and the first session
// (constants/session.hpp: a hand pan in the 8 m studio), the window, as it was left at the last launch.
#pragma once

#include <memory>

#include <juce_gui_basics/juce_gui_basics.h>

#include "app/audio/studio_audio.hpp"
#include "app/preferences/studio_preferences.hpp"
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

    // the session the studio opens with (the device's rate and block filled in when it starts)
    static StudioSetup first_setup();

private:
    std::unique_ptr<StudioPreferences> preferences_;
    std::unique_ptr<StudioLookAndFeel> look_;
    std::unique_ptr<StudioAudio> audio_;
    std::unique_ptr<StudioWindow> window_;
};
} // namespace grms::ui
