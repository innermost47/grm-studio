// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// The hand pan roll (app/widgets/hand_pan_roll.hpp), drawn and handled: choices, not measurements, from GRM Hand Pan
// v0.2.3 (constants/sequencer.hpp and constants/sizes.hpp there), for Anthony's eye and hand to tune.
#pragma once

#include <cstddef>

namespace grms::ui::roll
{
// ---- the drawing: each column outwards shrinks a field's circle this much (of the ding's), the arc lifts the middle
// of a line this much (of a line's height), a circle fills this much of its room
inline constexpr double CIRCLE_SHRINK = 0.1;
inline constexpr double ARC_LIFT = 0.9;
inline constexpr double CIRCLE_FILL = 0.46;
// a harmonic's figure (5 or 8) fills this share of its circle's height
inline constexpr float HARMONIC_LABEL_SHARE = 0.7f;
// the sweet spots drawn in a field: a dash this long (of the field's radius), on circles at least this big
inline constexpr double ZONE_MARK = 0.14;
inline constexpr double ZONE_MIN_RADIUS = 9.0; // px
inline constexpr float ZONE_OPACITY = 0.45f;
// a bar's number in its badge: the badge's fill and ring (of the accent), its size; a beat's number's height
inline constexpr float BADGE_FILL = 0.18f;
inline constexpr float BADGE_RING = 0.55f;
inline constexpr float BADGE_HEIGHT = 18.0f;
inline constexpr float BAR_LABEL_HEIGHT = 20.0f;
inline constexpr float BEAT_LABEL_HEIGHT = 16.0f;
// a muted hit's bar runs across its circle but this share of its width at each end
inline constexpr float MUTE_INSET = 0.2f;

// ---- taking a hit: within this share of its radius, its body (a drag moves it); beyond, up to a few pixels past its
// circle, its rim (a drag up or down sets how loud)
inline constexpr double HIT_BODY_SHARE = 0.6;
inline constexpr double HIT_RIM_MARGIN = 4.0; // px
// a vertical drag of so many pixels takes a hit's circle from the smallest to the biggest
inline constexpr double HIT_SIZE_DRAG_PIXELS = 160.0;
// a hit put this close to a sweet spot ('D', 'O', 'P'; of the field's radius) lands on it
inline constexpr double SNAP_DISTANCE = 0.08;

// ---- the wheel (app/roll/wheel_gestures.hpp), in JUCE's wheel units: a gesture asks for its bar once its deltas add
// up to this; a pause this long ends it; deltas that fell this many times under their peak, then rose this many
// times above their trough, start another (a new swipe over the inertia of the one before)
inline constexpr double WHEEL_GESTURE_THRESHOLD = 0.04;
inline constexpr double WHEEL_GESTURE_GAP_MS = 80.0;
inline constexpr double WHEEL_GESTURE_RISE = 2.0;
// the roll glides to the bar asked for: the part of the way left that remains after a second (exp(-rate))
inline constexpr double SCROLL_RATE = 32.0; // 1/s

// ---- a hit lights when it plays, then fades: its light falls by e in so long, out under the threshold; its halo
// spreads this much past its circle and is this strong
inline constexpr double GLOW_SECONDS = 0.9;
inline constexpr float GLOW_THRESHOLD = 0.01f;
inline constexpr double GLOW_SPREAD = 1.7;
inline constexpr float GLOW_STRENGTH = 0.75f;
// the lines that stand out: a bar's first, a beat's, an off-beat's, the others (of the way from a hairline's colour to
// a dim text's)
inline constexpr float MARK_DOWNBEAT = 0.85f;
inline constexpr float MARK_BEAT = 0.55f;
inline constexpr float MARK_OFF_BEAT = 0.3f;
inline constexpr float MARK_OTHER = 0.0f;

// ---- the others, under the part composed (app/roll/ghost_painter.hpp; Anthony, 16/12/2026): faint, never edited
inline constexpr float GHOST_FILL = 0.30f;  // the trail of a finger laid
inline constexpr float GHOST_LINE = 0.70f;  // a note's ring, a stroke without a pitch
inline constexpr float GHOST_GAP = 0.45f;   // the ring of a gap: a note the hand pan composed does not have
inline constexpr float GHOST_DASH = 3.0f;   // px of its dashes
inline constexpr float GHOST_STROKE_MIN = 1.0f; // px of a stroke without a pitch, the softest...
inline constexpr float GHOST_STROKE_MAX = 3.0f; // ...and the loudest

// ---- the panel: its header, the gutters of the bars' numbers and of the steps' lights, the fields' names, the
// toolbar, a toolbar's button, the switch of the left-hander, the choices of a header
inline constexpr int HEADER_HEIGHT = 56;
inline constexpr int GUTTER = 36;
inline constexpr int NAMES = 28;
inline constexpr int FOOTER = 48;
inline constexpr int TOOL_WIDTH = 84;
inline constexpr int CHOICE_WIDTH = 96;
inline constexpr int SWITCH_WIDTH = 132;
inline constexpr int SOLO_WIDTH = 84;
inline constexpr int NAME_WIDTH = 220;
// the column left of the roll (app/roll/roll_navigator.hpp): the cards, the players and their instruments
inline constexpr int NAVIGATOR = 208;
inline constexpr int NAV_ROW = 26;      // a card, a player, an instrument
inline constexpr int NAV_HEADING = 28;  // CARDS, PLAYERS
inline constexpr int NAV_LETTER = 20;   // a variant's letter, on its card's row
inline constexpr int NAV_CHECK = 14;    // the box ticked to show an instrument's notes
inline constexpr float NAV_DOT = 8.0f;  // its colour on the roll
inline constexpr int BAR_BADGE = 22;
inline constexpr float LED_PLAYING = 10.0f, LED_BEAT = 7.0f, LED_STEP = 4.0f;
} // namespace grms::ui::roll
