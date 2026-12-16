// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// The studio remembers its window from one launch to the next: nothing at the first launch (the window then fills the
// screen), the state written when it quits read back at the next launch, a state that does not parse refused (the
// window then fills the screen), the file in the user's settings folder; the conductor's height as it was dragged.
#include <juce_gui_basics/juce_gui_basics.h>

#include "app/preferences/studio_preferences.hpp"
#include "constants/ui/preferences.hpp"
#include "support/test_report.hpp"

using namespace grms;

int main()
{
    test::TestReport report("studio_preferences");
    const juce::TemporaryFile temporary(".settings");
    const juce::File file = temporary.getFile();

    report.expect(ui::StudioPreferences(file).window_state().isEmpty(), "first launch: no window remembered");

    const juce::String filled = "fs 120 80 1440 860";
    ui::StudioPreferences(file).set_window_state(filled);
    report.expect(file.existsAsFile(), "the state written when the studio quits");
    report.expect(ui::StudioPreferences(file).window_state() == filled, "the next launch reads it back, full screen");

    const juce::String windowed = "200 100 1000 700";
    ui::StudioPreferences(file).set_window_state(windowed);
    report.expect(ui::StudioPreferences(file).window_state() == windowed, "a window left smaller is opened smaller");
    const bool none = ui::StudioPreferences(file).height(ui::preferences::CONDUCTOR_HEIGHT) == 0 &&
                      ui::StudioPreferences(file).height(ui::preferences::PLAYERS_HEIGHT) == 0;
    ui::StudioPreferences(file).set_height(ui::preferences::CONDUCTOR_HEIGHT, 340);
    ui::StudioPreferences(file).set_height(ui::preferences::PLAYERS_HEIGHT, 280);
    report.expect(none && ui::StudioPreferences(file).height(ui::preferences::CONDUCTOR_HEIGHT) == 340 &&
                      ui::StudioPreferences(file).height(ui::preferences::PLAYERS_HEIGHT) == 280 &&
                      ui::StudioPreferences(file).window_state() == windowed,
                  "the conductor's height: none at first, then as it was dragged, the window's state kept");

    const juce::ScopedJuceInitialiser_GUI gui;
    juce::ResizableWindow window("probe", false);
    report.expect(!window.restoreWindowStateFromString({}) && !window.restoreWindowStateFromString("fs 1 2"),
                  "nothing, or a state that does not parse, is refused: the window then fills the screen");

    const juce::File user = ui::StudioPreferences::user_file();
    report.expect(user.getFileName() == juce::String(ui::preferences::APPLICATION_NAME) +
                                            ui::preferences::FILE_SUFFIX &&
                      user.getParentDirectory().getFileName() == ui::preferences::FOLDER_NAME,
                  "kept in the user's settings folder: " + user.getFullPathName().toStdString());
    return report.finish();
}
