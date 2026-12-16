// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// The studio window's layout (app/studio_view.hpp), in logical pixels: the column beside the room, the window at
// first, the sound card's settings.
#pragma once

namespace grms::ui::layout
{
inline constexpr int SIDE_COLUMN = 340;
inline constexpr int WINDOW_WIDTH = 1440;
inline constexpr int WINDOW_HEIGHT = 860;
inline constexpr int SETTINGS_HEIGHT = 420;
inline constexpr int ROOM_MIN = 200;    // the room's least height, the conductor dragged up
inline constexpr int SPLIT_HANDLE = 8;  // the bar dragged between the room and the conductor
} // namespace grms::ui::layout
