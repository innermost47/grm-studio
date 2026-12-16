// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// The catalogue: every sort of instrument the studio plays, and what each asks of the body of its player
// (models/instrument_kind.hpp, modules/players/stand_planner.hpp). How an instrument is held and played is a fact of
// its practice, sourced where it is written down, a choice said as such where it is not: part of it stays a matter of
// how one plays (Anthony, 16/12/2026). Grown as the engine plays more instruments. Sources:
//   [RS07]  F. Rohner, S. Schaerer, "History, development and tuning of the HANG", Proc. ISMA 2007, Barcelona: the
//           Hang "is played with the hands", resting on the player's knees; the hands strike the fields, one or both.
// A hand pan stands on a stand at the height of the hips when its player stands (a choice); it reaches out as far as
// its rim (constants/handpan/body.hpp [PU]).
#pragma once

#include <array>

#include "constants/handpan/body.hpp"
#include "models/instrument_kind.hpp"
#include "models/limb.hpp"

namespace grms::catalogue
{
inline constexpr InstrumentKind HAND_PAN{
    "hand_pan",
    "Hand pan",
    {{{"strikes the fields", {Limb::left_hand, Limb::right_hand}, LimbUse::strikes, 1, 2, Side::strong, false}}},
    1,
    nullptr,
    {BodyPlace::lap, BodyPlace::before_hips, handpan::HANG_DIAMETER / 2.0, handpan::HANG_HEIGHT / 2.0,
     handpan::HANG_HEIGHT / 2.0}, // played on its top shell, as high as its lowest point is low
    true};                         // each field tuned to its note

inline constexpr std::array<const InstrumentKind*, 1> KINDS{&HAND_PAN};
} // namespace grms::catalogue
