// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// What the studio remembers from one launch to the next, in the user's settings folder (constants/ui/preferences.hpp):
// the window's size and whether it filled the screen, the conductor's height, the projects opened last. Read on the message thread, written when the studio quits.
#pragma once

#include <juce_data_structures/juce_data_structures.h>

namespace grms::ui
{
class StudioPreferences
{
public:
    // kept in `file` (user_file(): the user's settings folder)
    explicit StudioPreferences(const juce::File& file);

    static juce::File user_file();

    // the window as it was left (ResizableWindow::getWindowStateAsString), empty at the first launch
    juce::String window_state();
    void set_window_state(const juce::String& state);

    // the height an area was dragged to (`which`: constants/ui/preferences.hpp, the conductor under the room, the
    // players over the instrument picked), 0 at the first launch
    int height(const char* which);
    void set_height(const char* which, int height);

    // the projects opened or saved last, the last first (juce::RecentlyOpenedFilesList::toString), empty at the first
    // launch
    juce::String recent_projects();
    void set_recent_projects(const juce::String& recent);

private:
    juce::PropertiesFile file_;
};
} // namespace grms::ui
