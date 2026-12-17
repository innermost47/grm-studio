// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// The players' cards in the column beside the room (app/widgets/stand_column.hpp, app/widgets/player_card.hpp), and
// the instrument picked under them (app/widgets/instrument_panel.hpp), in logical pixels.
#pragma once

namespace grms::ui::stand
{
inline constexpr int HEADING = 28;        // "PLAYERS" over the cards
inline constexpr int PLAYER_ROW = 32;     // a card's name, posture and the button that removes the player
inline constexpr int INSTRUMENT_ROW = 26; // an instrument of the stand: its name, its scale, its button
inline constexpr int ADD_ROW = 30;        // the button that adds an instrument of the catalogue
inline constexpr int REASON_ROW = 30;     // why it is disabled, on two lines at most
inline constexpr int CARD_GAP = 8;
inline constexpr int PLAYERS_HEIGHT = 330; // at the first launch, then as the user drags the bar under the players
inline constexpr int PLAYERS_MIN = 120;    // the players' least height
inline constexpr int PICKED_MIN = 320;     // the instrument picked's least height, the players dragged down
inline constexpr float PICKED_TINT = 0.12f; // opacity of the accent behind the instrument picked
inline constexpr int NOTE_COLUMNS = 4;      // the fields' notes chosen in place, in a grid
inline constexpr int VALUE_ROW = 22;       // a row of the panel: a name on the left, its value on the right
inline constexpr double HEIGHT_STEP = 0.01; // m, a step of an instrument's height
// a didgeridoo's bore chosen in place (app/widgets/didgeridoo_controls.hpp), held within what was measured
inline constexpr double BORE_LENGTH_STEP = 0.05;   // m
inline constexpr double BORE_DIAMETER_STEP = 0.002; // m, at its mouth or its open end
inline constexpr double FLARE_STEP = 0.05;          // of its length, where its flare starts
} // namespace grms::ui::stand
