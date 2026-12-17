// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// What each colour of the palette (constants/ui/palette.hpp) is for: every widget asks for a role, never for a raw
// colour, so one design system dresses the whole studio and every instrument in it. ARGB, without JUCE.
#pragma once

#include <array>
#include <cstddef>
#include <cstdint>

#include "constants/ui/palette.hpp"
#include "models/hand.hpp"

namespace grms::ui::colours
{
inline constexpr std::uint32_t WINDOW = palette::GRAPHITE_DEEP;   // behind everything
inline constexpr std::uint32_t PANEL = palette::GRAPHITE;         // panels, modals
inline constexpr std::uint32_t RAISED = palette::GRAPHITE_RAISED; // buttons, fields, knob bodies
inline constexpr std::uint32_t LINE = palette::GRAPHITE_LINE;     // hairlines, borders, knob tracks
inline constexpr std::uint32_t TEXT = palette::STEEL_WHITE;
inline constexpr std::uint32_t TEXT_DIM = palette::STEEL_GREY; // captions, secondary text
inline constexpr std::uint32_t ACCENT = palette::STRAW;        // values, what is on, what is selected
inline constexpr std::uint32_t SIGNAL = palette::BLUE;         // what plays: the playhead, a sounding note

// a player's two hands, told apart at a glance (warm the right, cool the left), and what no hand can play (a roll's
// hit the player refuses: the instrument saying no)
inline constexpr std::uint32_t RIGHT_HAND = palette::STRAW_LIGHT;
inline constexpr std::uint32_t LEFT_HAND = palette::BLUE_PALE;
inline constexpr std::uint32_t REFUSED = palette::BRONZE;

// the room seen from the listener (app/widgets/room_view.hpp): its floor, lighter than the dark around it so that the
// instruments' shadows show on it, and the room's three axes while a stand is moved, turned or raised (as 3D studios
// draw x, y, z: the temper colours nearest red, green and blue)
inline constexpr std::uint32_t FLOOR = palette::GRAPHITE;
inline constexpr std::uint32_t SHADOW = palette::GRAPHITE_DEEP;
inline constexpr std::uint32_t AXIS_X = palette::BRONZE;
inline constexpr std::uint32_t AXIS_Y = palette::STRAW_LIGHT;
inline constexpr std::uint32_t AXIS_Z = palette::BLUE_PALE;

// each kind of instrument, its body and its rings in the room (app/room/instrument_figure.hpp), told apart at a glance:
// the hand pan the accent's straw, the didgeridoo the temper's purple (Anthony, 17/12/2026; one day each instrument's
// own, chosen by the user)
inline constexpr std::uint32_t HAND_PAN = palette::STRAW;
inline constexpr std::uint32_t DIDGERIDOO = palette::PURPLE;

inline constexpr std::uint32_t of_hand(Hand hand) { return hand == Hand::right ? RIGHT_HAND : LEFT_HAND; }

// a level meter's zones (constants/ui/meter.hpp): under the alignment level, up to the permitted maximum, above it,
// and its clip lamp
inline constexpr std::uint32_t METER_LOW = palette::BLUE_PALE;
inline constexpr std::uint32_t METER_NOMINAL = palette::STRAW_LIGHT;
inline constexpr std::uint32_t METER_HOT = palette::STRAW;
inline constexpr std::uint32_t METER_CLIP = palette::BRONZE;

// a series of things told apart by colour (notes of a roll, curves of a plot), in the order heat brings them
inline constexpr std::array<std::uint32_t, 6> TEMPER{palette::STRAW_LIGHT, palette::STRAW, palette::BRONZE,
                                                     palette::PURPLE,      palette::BLUE,  palette::BLUE_PALE};
// the series taken far apart first, for things side by side (the parts of the master card: Groove beside Fill)
inline constexpr std::array<std::size_t, 6> TEMPER_APART{0, 3, 1, 4, 2, 5};
// the others on a roll, an instrument a colour (the same on every roll): none of the hands', nor the signal's of the
// line playing; a ring, where the part's own hits are discs and a refused one is crossed
inline constexpr std::array<std::uint32_t, 3> GHOSTS{palette::PURPLE, palette::STRAW, palette::BRONZE};
} // namespace grms::ui::colours

namespace grms::ui::opacity
{
inline constexpr float HOVER = 0.08f;   // the text colour washed over a surface under the mouse
inline constexpr float PRESSED = 0.16f; // the same, held down
inline constexpr float DISABLED = 0.4f; // a control that cannot be used
inline constexpr float VEIL = 0.6f;     // the window dimmed behind a modal
inline constexpr float EQUATIONS = 0.3f; // the GRM's equations behind a dialog
} // namespace grms::ui::opacity
