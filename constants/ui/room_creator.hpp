// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// The room creator (app/widgets/room_creator.hpp), in logical pixels: a large dialog, the place seen from outside on
// the left (app/widgets/place_view.hpp), what builds it on the right; how the place is turned, drawn and sized.
#pragma once

#include <array>

namespace grms::ui::room_creator
{
inline constexpr int WIDTH = 1320;          // the dialog, held within the window
inline constexpr int CONTENT_HEIGHT = 700;  // what it holds below its title
inline constexpr int COLUMN = 400;          // the column that builds the place
inline constexpr int HEADING = 28;          // a heading of the column
inline constexpr int PLACE_ROW = 44;        // a place offered: its name, what it is for
inline constexpr int ROW = 28;              // a measure, a face
inline constexpr int LABEL = 110;           // a row's label
inline constexpr int SWATCH = 12;           // a face's colour
inline constexpr int LEGEND = 8;            // the bar from what reflects to what absorbs, beside the faces' heading
inline constexpr int LEGEND_WIDTH = 96;     // that bar, between its two words
inline constexpr int DONE = 200;            // the button that starts composing

// ---- the place seen from outside: a narrow view, from above one corner; dragged round, the wheel nearer or farther
inline constexpr double FIELD_OF_VIEW = 40.0;   // degrees across the view
inline constexpr double AZIMUTH = -140.0;       // degrees, where the eyes stand round the place at first (behind)
inline constexpr double ELEVATION = 38.0;       // degrees above the floor at first
inline constexpr double ELEVATION_MIN = 8.0;
inline constexpr double ELEVATION_MAX = 85.0;
inline constexpr double DRAG = 0.35;            // degrees turned per pixel dragged
inline constexpr double FIT = 1.15;             // the place's diagonal fills the view's width over this
inline constexpr double ZOOM_MIN = 0.5, ZOOM_MAX = 2.5, ZOOM_STEP = 1.12;
inline constexpr double TARGET_HEIGHT = 0.35;   // of the place's height: where the eyes look

// ---- drawn
inline constexpr float FACE_FILL = 0.85f;    // a face seen from inside
inline constexpr float FACE_HIDDEN = 0.35f;  // the outline of a face between the eyes and the inside
inline constexpr float GRID = 0.4f;          // the floor's metre grid, in the panel's colour
inline constexpr float PICKED = 2.0f;        // px: the outline of the face picked
inline constexpr double GRID_STEP = 1.0;     // m
inline constexpr float HEAD = 7.0f;          // px: the listener's head
// a handle on each wall and the ceiling, always drawn (a face pushed out or pulled in): its dot, where it is grabbed,
// the stub that points out of the face, its measure told while it is dragged
inline constexpr float HANDLE = 6.0f;        // px: the dot's radius
inline constexpr float HANDLE_GRAB = 12.0f;  // px: grabbed this near its middle
inline constexpr double HANDLE_STUB = 0.5;   // m out of the face
inline constexpr float HANDLE_LINE = 1.5f;   // px

// ---- a measure stepped: finer in a small place
inline constexpr std::array<double, 3> STEP_LIMITS{5.0, 20.0, 1.0e9}; // m: up to each, the step below
inline constexpr std::array<double, 3> STEPS{0.1, 0.5, 1.0};          // m
} // namespace grms::ui::room_creator
