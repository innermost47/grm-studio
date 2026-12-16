// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// What the studio remembers from one launch to the next, in the user's settings folder (constants/ui/preferences.hpp):
// the window's size and whether it filled the screen, the conductor's height. Read on the message thread, written when the studio quits.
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

    // the height given to the conductor under the room (0 at the first launch)
    int conductor_height();
    void set_conductor_height(int height);

private:
    juce::PropertiesFile file_;
};
} // namespace grms::ui
