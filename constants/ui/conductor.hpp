// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// The conductor under the room (app/widgets/conductor_panel.hpp), in logical pixels: the transport beside a strip of
// cards, each a section (models/section.hpp), a row per instrument with its part's miniature.
#pragma once

#include <array>

#include "constants/ui/sizes.hpp"

namespace grms::ui::conductor
{
inline constexpr int PANEL_HEIGHT = 212; // at the first launch, then as the user drags it
inline constexpr int PANEL_MIN = 120;
inline constexpr int TRANSPORT_WIDTH = 244;
inline constexpr int CARD_WIDTH = 192;
inline constexpr int CARD_PADDING = spacing::LG; // between a card's edge and what it holds
inline constexpr int FOLDED_WIDTH = 44; // a card folded: its unfold button (a margin round it), its letter playing,
                                        // its name upright
inline constexpr int CARD_HEADER = 102; // its name, its bars and repeats, its variants, the variant of each repeat
inline constexpr int VARIANT_ROW = 20;   // its variants' tabs
inline constexpr int VARIANT_TAB = 22;   // px of a variant's tab
inline constexpr int VARIANT_CROSS = 10; // px of the cross that removes the variant shown
inline constexpr int ORDER_ROW = 22;     // the variant each repeat plays, a ring filling round the one playing
inline constexpr int ORDER_CELL = 20;    // px of a repeat's cell, at most
inline constexpr float PLAYING_DOT = 4.0f; // px of the dot on the variant tab playing
inline constexpr int META_ROW = 16;      // its bars, signature and repeats
inline constexpr float LANE_MINIATURE_STROKE = 1.0f; // px: a didgeridoo lane drawn small on a card
inline constexpr int PART_ROW = 40;    // an instrument: its part's name over its miniature
inline constexpr int DRAG_THRESHOLD = 4; // px a press must travel before it drags a card
inline constexpr int STEPPER_ARROW = 10; // px of each arrow of a value chosen in place, always drawn
inline constexpr float ROW_TINT = 0.12f; // opacity of the accent behind the row composed, or playing the part composed

// the master card, at the conductor's right and always there (app/widgets/master_card.hpp; Anthony, 16/12/2026: as a
// mixing desk's master): the piece's concrete order, a column a repeat (as wide as it lasts), a row an instrument
inline constexpr int MASTER_WIDTH = 380;
inline constexpr int MASTER_LABEL = 72;   // the instruments' names, left of the timeline
inline constexpr int MASTER_RULER = 16;   // a row of the sections' names, then one of each repeat's variant
inline constexpr int MASTER_ROW = 22;     // an instrument's row, at most
inline constexpr float MASTER_FILL = 0.35f; // a part's colour inside its cell
inline constexpr float MASTER_PLAYING = 0.10f; // the text colour over the repeat playing

// the bars and repeats a section's menu offers
inline constexpr std::array<int, 8> BAR_CHOICES{1, 2, 3, 4, 6, 8, 12, 16};
inline constexpr std::array<int, 8> REPEAT_CHOICES{1, 2, 3, 4, 6, 8, 12, 16};

// a hit in a miniature: a dot from the smallest circle to the biggest (px)
inline constexpr float HIT_DOT_MIN = 1.2f;
inline constexpr float HIT_DOT_MAX = 3.2f;

// the bars a new section lasts
inline constexpr int SECTION_BARS_DEFAULT = 4;
} // namespace grms::ui::conductor
