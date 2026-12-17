// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// A roll of Feel lanes drawn (app/roll/lane_painter.hpp, app/roll/didgeridoo_roll.hpp; Anthony, 17/12/2026: the lanes
// stacked on one time axis): choices of drawing, not measurements.
#pragma once

#include "models/time_signature.hpp"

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
inline constexpr float CHOSEN_FILL = 0.12f;   // the stretch chosen, across the lanes
inline constexpr float CHOSEN_MARK = 4.0f;    // px: its bar along the top of the ruler
inline constexpr float PROFILES_SHARE = 0.32f; // of the roll's width, at most, for the profiles beside the lanes
// a profile's chip (app/roll/profile_chip.hpp): what it writes on two bars of 2/4 (a bar's end, every other bar and a
// beat's groove all seen), drawn in a chip this wide and high (three rows of them beside a lane), its own lane's
// curve this thick, the others' this faint
inline constexpr TimeSignature PROFILE_SAMPLE{2, 4};
inline constexpr int PROFILE_SAMPLE_BARS = 2;
inline constexpr int PROFILE_WIDTH = 44;       // px
inline constexpr int PROFILE_HEIGHT = 18;      // px, Reset too
inline constexpr float PROFILE_STROKE = 1.5f;  // px
inline constexpr float PROFILE_OTHERS = 0.35f;
} // namespace grms::ui::feel_roll
