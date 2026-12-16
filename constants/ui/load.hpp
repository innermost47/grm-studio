// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// The dialog that chooses which instruments of a project too large for the machine are played
// (app/widgets/load_chooser.hpp), in logical pixels: a card per instrument, its picture, the bar of the load.
#pragma once

namespace grms::ui::load
{
inline constexpr int CARD_HEIGHT = 76;
inline constexpr int PICTURE_WIDTH = 96; // the instrument drawn, on the card's left
inline constexpr int CARDS_SHOWN = 4;    // cards seen at once, the rest scrolled to
inline constexpr int BAR_HEIGHT = 8;     // the load's bar
inline constexpr int BAR_ROW = 36;       // the load told over its bar
inline constexpr int MESSAGE_ROW = 40;
inline constexpr double PICTURE_FILL = 0.7;      // of the picture's least side the instrument spans
inline constexpr double PICTURE_DISTANCE = 1.5;   // m from the eyes to the instrument, a narrow view
inline constexpr double PICTURE_ELEVATION = 40.0; // degrees: the instrument seen from above its player's side
} // namespace grms::ui::load
