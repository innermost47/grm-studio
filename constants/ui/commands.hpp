// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// The studio's commands (app/studio_application.hpp), by the number JUCE's command manager knows them by (JUCE's own
// below 0x1000: quit is StandardApplicationCommandIDs::quit), and the menu items of the projects opened last (from
// RECENT_FIRST, one each).
#pragma once

namespace grms::ui::commands
{
inline constexpr int NEW_PROJECT = 0x2001;
inline constexpr int OPEN_PROJECT = 0x2002;
inline constexpr int SAVE_PROJECT = 0x2003;
inline constexpr int SAVE_PROJECT_AS = 0x2004;
inline constexpr int UNDO = 0x2101;
inline constexpr int REDO = 0x2102;
inline constexpr int PLAY_STOP = 0x2201;

inline constexpr int RECENT_FIRST = 0x3000;
inline constexpr const char* FILE_MENU = "File";
inline constexpr const char* EDIT_MENU = "Edit";
inline constexpr const char* TRANSPORT_MENU = "Transport";
inline constexpr const char* PROJECT_CATEGORY = "Project";
inline constexpr const char* EDIT_CATEGORY = "Edit";
inline constexpr const char* TRANSPORT_CATEGORY = "Transport";
} // namespace grms::ui::commands
