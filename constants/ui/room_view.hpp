// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// The room seen from the listener (app/widgets/room_view.hpp, app/room/room_camera.hpp): a pinhole at the listener's
// eyes, looking where their head turns, its horizon lifted to show the floor the instruments stand on. Choices of
// drawing, not measurements.
#pragma once

namespace grms::ui::room_view
{
inline constexpr double FIELD_OF_VIEW = 90.0; // degrees across the view
inline constexpr double HORIZON = 0.36;       // of the view's height, from its top
inline constexpr double NEAR = 0.1;           // m: nearer than this, nothing is drawn
inline constexpr double FLOOR_GRID = 1.0;     // m between the floor's lines
inline constexpr int CIRCLE_POINTS = 48;      // a circle drawn as a polygon of this many sides
inline constexpr int DOME_SLICES = 8;         // a shell's dome drawn as this many level slices, rim to top
inline constexpr int RINGS = 3;               // around an instrument, its level radiated
inline constexpr double RING_SPACING = 0.12;  // m between them, outside its body
inline constexpr float RADIATED_FLOOR_DB = -60.0f; // an instrument this quiet at 1 m glows no more
inline constexpr float GLOW_DECAY_DB_PER_SECOND = 24.0f; // the glow falls back this fast after a strike
inline constexpr double TURN_DEGREES_PER_PIXEL = 0.25; // dragging the room turns the head
inline constexpr double WALL_MARGIN = 0.3;    // m: an instrument stays this far from the walls
inline constexpr int DRAG_START = 4;          // px moved before a press becomes a drag
inline constexpr int STRIKE_VELOCITY = 100;   // a field clicked
inline constexpr int HEAD_DIAL = 96;          // px: the head's dial, bottom right; pressed or dragged, the head faces
                                              // the pointer
inline constexpr float HEAD_DOT = 8.0f;       // px: the head in its dial
inline constexpr float HEAD_WEDGE = 0.5f;     // radians each side of where the head faces
inline constexpr float SHELL_TINT = 0.15f;    // the accent over a silent instrument's body
inline constexpr float SHELL_GLOW = 0.5f;     // and more of it as it sounds
inline constexpr float LINE_ALPHA = 0.7f;     // the room's edges and floor lines
inline constexpr float DIMPLE_TINT = 0.35f;   // the accent over a field's dimple

// a didgeridoo drawn (app/room/didgeridoo_figure.hpp): its bore as this many stations from the lips to the open end,
// each a cross-section of its true diameter; the stand under its open end, when it leans on one, two legs from this
// far up the bore down to the floor, their feet this far each side of it
inline constexpr int BORE_STATIONS = 16;
inline constexpr double SUPPORT_FROM_END = 0.12; // m along the bore, back from the open end
inline constexpr double SUPPORT_SPREAD = 0.12;   // m on the floor, each side of the bore
inline constexpr double SUPPORT_LEG = 0.02;      // m, a leg's thickness

// each instrument's shadow on the floor, under a light straight above: as wide as it is, blurred the more the higher
// it stands (its penumbra: as wide whatever the size of what casts it, sharp where it touches the floor), darkest
// under its axis
inline constexpr float SHADOW_ALPHA = 0.9f;      // under its axis, all the layers together
inline constexpr int SHADOW_LAYERS = 6;          // the blur drawn as this many shadows, each wider
inline constexpr double SHADOW_PENUMBRA = 0.156; // m the widest adds per metre of height (a hand pan's as it was drawn:
                                                 // 0.6 of its 26 cm radius)

// the notes played, on the instruments (app/room/touch_marks.hpp): a strike shows this long, a disc where the hand
// struck (as large as the roll draws its hit, app/roll/roll_painter.cpp) fading, and a ripple spreading from it toward
// the field's edge, the farther the harder it struck; a laid finger shows as the smallest hit, a bar across it (a
// damper, as the roll's muted hit), ringed wider the harder it presses
inline constexpr double STRIKE_SECONDS = 0.8;
inline constexpr float STRIKE_ALPHA = 0.9f;
inline constexpr float RIPPLE_ALPHA = 0.7f;
inline constexpr float FINGER_RING_ALPHA = 0.5f;
inline constexpr double FINGER_RING_REACH = 0.8; // of the finger's radius, pressing as hard as a finger can

// diving into an instrument (ticket 14): the view glides from the listener's eyes to its player's place, this far
// behind it along its axis, at the listener's height, in this long (eased in and out); its roll fades in over the
// last part of the way, from this depth on
inline constexpr double DIVE_DISTANCE = 0.7;  // m
inline constexpr double DIVE_SECONDS = 0.6;   // s
inline constexpr double DIVE_FADE_FROM = 0.6; // of the way

// the guides drawn while a stand is moved, turned or raised (app/room/stand_guides.hpp, Anthony, 16/12/2026): where
// the instrument grabbed stood and stands, on the floor; the arc it went through round its player; a rule from the
// floor beside it, the heights it may stand at tinted, the elbow marked
inline constexpr double GUIDE_ASIDE = 0.15;       // m between the instrument's edge and the rule
inline constexpr float GUIDE_AXIS_ALPHA = 0.7f;   // the room's axes through the instrument
inline constexpr float GUIDE_SWEEP_ALPHA = 0.18f; // the part of the turn swept, filled
inline constexpr int GUIDE_ARC_POINTS = 48;       // a whole turn drawn as this many segments
inline constexpr double GUIDE_TICK = 0.1;         // m between the rule's ticks
inline constexpr float GUIDE_TICK_LENGTH = 6.0f;  // px, a tick (twice that every metre)
inline constexpr float GUIDE_BAND = 4.0f;         // px, the heights it may stand at, along the rule
inline constexpr float GUIDE_BAND_ALPHA = 0.35f;
inline constexpr float GUIDE_START_ALPHA = 0.45f; // where the gesture began
inline constexpr float GUIDE_DASH = 4.0f;         // px, a dash and a gap of a dashed guide
} // namespace grms::ui::room_view
