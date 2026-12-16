// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// Spacing, borders and corners of the interface, in logical pixels on a grid of 4. They are never multiplied by a
// zoom: the window scales the whole interface at once (one transform), so these stay the same at every size.
#pragma once

namespace grms::ui::spacing
{
inline constexpr int XS = 2;
inline constexpr int SM = 4;
inline constexpr int MD = 8;
inline constexpr int LG = 12;
inline constexpr int XL = 16;
inline constexpr int XXL = 24;
} // namespace grms::ui::spacing

namespace grms::ui::borders
{
inline constexpr float HAIRLINE = 1.0f; // panel and field outlines
inline constexpr float RING = 1.5f;     // knob tracks and pointers
inline constexpr float CORNER = 4.0f;   // every rounded rectangle
} // namespace grms::ui::borders

namespace grms::ui::dimensions
{
inline constexpr float KNOB_TRACK = 3.0f; // the arc of a knob, its value drawn over its track
inline constexpr int KNOB = 44;           // a knob's diameter
inline constexpr int CAPTION = 16;        // the line under a knob
inline constexpr int BUTTON_HEIGHT = 26;  // buttons, fields, lists
inline constexpr int ICON_BUTTON = 26;    // a square icon button
inline constexpr int ICON_PADDING = 6;    // between an icon button's edge and its glyph
inline constexpr int SWITCH_WIDTH = 28;
inline constexpr int SWITCH_HEIGHT = 16;
inline constexpr int PANEL_TITLE = 28; // a panel's title bar
inline constexpr int MENU_BAR = 24;    // the window's menus (File...), where the system does not draw them
inline constexpr int MENU_ITEM = 26;   // a line of a menu
inline constexpr float MENU_CHEVRON = 3.0f; // half the height of a sub-menu's chevron
inline constexpr int MODAL_WIDTH = 620;
inline constexpr int MODAL_SIDE = 170; // a modal's column of the GRM's equations
inline constexpr int MODAL_PADDING = 24;
inline constexpr int DIALOG_BUTTON = 96; // an answer's button in a dialog, at least
inline constexpr int METER_CHANNEL = 6; // the width of one channel of a level meter
inline constexpr int METER_LAMP = 4;    // a level meter's clip lamp
inline constexpr int LEVEL_AREA = 150;  // the level at the ears under the instrument picked, at most
inline constexpr int NAME_PENCIL = 12;  // the pencil after a name that can be renamed
} // namespace grms::ui::dimensions
