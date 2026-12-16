// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// The conductor under the room (app/widgets/conductor_panel.hpp), in logical pixels: the transport beside a strip of
// cards, each a section (models/section.hpp), a row per instrument with its part's miniature.
#pragma once

#include <array>

namespace grms::ui::conductor
{
inline constexpr int PANEL_HEIGHT = 212; // at the first launch, then as the user drags it
inline constexpr int PANEL_MIN = 120;
inline constexpr int TRANSPORT_WIDTH = 244;
inline constexpr int CARD_WIDTH = 184;
inline constexpr int CARD_HEADER = 48; // its name, then its bars and repeats
inline constexpr int PART_ROW = 40;    // an instrument: its part's name over its miniature
inline constexpr int PROGRESS = 3;     // the bar along a card's top that fills as it plays
inline constexpr int DRAG_THRESHOLD = 4; // px a press must travel before it drags a card
inline constexpr int STEPPER_ARROW = 10; // px of each arrow of a value chosen in place, shown when the mouse is over it
inline constexpr float ROW_TINT = 0.12f; // opacity of the accent behind the row composed, or playing the part composed

// the bars and repeats a section's menu offers
inline constexpr std::array<int, 8> BAR_CHOICES{1, 2, 3, 4, 6, 8, 12, 16};
inline constexpr std::array<int, 8> REPEAT_CHOICES{1, 2, 3, 4, 6, 8, 12, 16};

// a hit in a miniature: a dot from the smallest circle to the biggest (px)
inline constexpr float HIT_DOT_MIN = 1.2f;
inline constexpr float HIT_DOT_MAX = 3.2f;

// the bars a new section lasts
inline constexpr int SECTION_BARS_DEFAULT = 4;
} // namespace grms::ui::conductor
