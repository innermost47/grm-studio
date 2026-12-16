// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// What the studio remembers from one launch to the next (app/preferences/studio_preferences.hpp): where its file
// lies, the name of each value in it.
#pragma once

namespace grms::ui::preferences
{
// <user settings folder>/GRM Studio/GRM Studio.settings (macOS: ~/Library/Application Support/GRM Studio/)
inline constexpr const char* APPLICATION_NAME = "GRM Studio";
inline constexpr const char* FOLDER_NAME = "GRM Studio";
inline constexpr const char* FILE_SUFFIX = ".settings";
inline constexpr const char* MAC_LIBRARY_FOLDER = "Application Support";

// the window as it was left: its bounds, and whether it filled the screen (ResizableWindow's own string)
inline constexpr const char* WINDOW_STATE = "window_state";
// the heights the bars between the areas were dragged to
inline constexpr const char* CONDUCTOR_HEIGHT = "conductor_height";
inline constexpr const char* PLAYERS_HEIGHT = "players_height";
// the projects opened or saved last, the last first (juce::RecentlyOpenedFilesList's own string)
inline constexpr const char* RECENT_PROJECTS = "recent_projects";
} // namespace grms::ui::preferences
