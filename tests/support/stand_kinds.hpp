// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// Sorts of instruments the engine does not play yet, described only by what they ask of a player's body, to try
// stands on (modules/players/stand_planner.hpp): a guitar holds both hands, a shaker one (the weak one first), a kick
// pedal on a cajon a foot (the strong one first), a hi-hat's pedal a foot (the weak one first) and its sticks the hands
// now and then, a didjeridoo the lips, the voice if it is free, and a hand unless it stands on its support.
#pragma once

#include "models/instrument_kind.hpp"
#include "models/limb.hpp"

namespace grms::test::stand_kinds
{
inline constexpr LimbSet HANDS{Limb::left_hand, Limb::right_hand};
inline constexpr LimbSet FEET{Limb::left_foot, Limb::right_foot};

inline constexpr InstrumentKind GUITAR{
    "guitar", "Guitar", {{{"holds the neck and the strings", HANDS, LimbUse::holds, 2, 2, Side::strong, false}}}, 1,
    nullptr};
inline constexpr InstrumentKind SHAKER{
    "shaker", "Shaker", {{{"shakes it", HANDS, LimbUse::holds, 1, 1, Side::weak, false}}}, 1, nullptr};
inline constexpr InstrumentKind KICK_PEDAL{
    "kick_pedal", "Cajon kick pedal", {{{"presses the pedal", FEET, LimbUse::holds, 1, 1, Side::strong, false}}}, 1,
    nullptr};
inline constexpr InstrumentKind HI_HAT{"hi_hat",
                                       "Hi-hat",
                                       {{{"opens and closes it", FEET, LimbUse::holds, 1, 1, Side::weak, false},
                                         {"strikes it", HANDS, LimbUse::strikes, 0, 2, Side::strong, false}}},
                                       2,
                                       nullptr};
inline constexpr InstrumentKind DIDJERIDOO{
    "didjeridoo",
    "Didjeridoo",
    {{{"blows into it", {Limb::mouth}, LimbUse::holds, 1, 1, Side::strong, false},
      {"sings into it", {Limb::voice}, LimbUse::holds, 0, 1, Side::strong, false},
      {"holds it", HANDS, LimbUse::holds, 1, 1, Side::weak, true}}},
    3,
    "Didjeridoo stand"};
} // namespace grms::test::stand_kinds
