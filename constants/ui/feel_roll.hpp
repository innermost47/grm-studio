// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// A roll of Feel lanes drawn (app/roll/lane_painter.hpp, app/roll/didgeridoo_roll.hpp; Anthony, 17/12/2026: the lanes
// stacked on one time axis): choices of drawing, not measurements.
#pragma once

namespace grms::ui::feel_roll
{
inline constexpr int NAMES = 84;          // px: the lanes' names, on the left
inline constexpr int RULER = 28;          // px: the bars and beats, on top
inline constexpr int LANE_GAP = 4;        // px between two lanes
inline constexpr int LANE_MIN = 36;       // px: a lane's least height
inline constexpr float CURVE_WIDTH = 2.0f; // px
inline constexpr float CURVE_FILL = 0.22f; // the curve's area, under it (or around its neutral)
inline constexpr float ZONE_FILL = 0.10f;  // a recipe's span, behind the curve
inline constexpr float ZONE_EDGE = 0.55f;  // its edges
inline constexpr float NEUTRAL_ALPHA = 0.5f; // the line where the lane rests
inline constexpr float NEUTRAL_DASH = 4.0f;  // px of its dashes
inline constexpr float BEAT_ALPHA = 0.35f;   // a beat's line across the lanes (a bar's whole)
inline constexpr float PLAYHEAD_WIDTH = 2.0f; // px
} // namespace grms::ui::feel_roll
