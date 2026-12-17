// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// The calls a didgeridoo player imitates and the accents of a groove, as the listening performance of 16b' plays
// them (tools/didgeridoo_score.hpp) and the didgeridoo's Feel profiles write them
// (instruments/didgeridoo/didgeridoo_profiles.hpp): "the heterodyne frequencies also glide ... often used to imitate the
// cries of animals" [W24]; every sung pitch within a man's phonation [HDP71]. Choices heard by Anthony.
#pragma once

namespace grms::didgeridoo
{
// a groove's push on each beat, over the player's own breath
inline constexpr double ACCENT = 0.25;
// a dingo's howl: the voice from low into falsetto, settling lower; the breath swelling with it
inline constexpr double HOWL_LOW = 170.0, HOWL_HIGH = 560.0, HOWL_END = 250.0; // Hz
inline constexpr double HOWL_PUSH = 0.15;
// a kookaburra: a cackle climbing, a chuckle falling; the breath bursting with each syllable
inline constexpr double CACKLE_LOW = 360.0, CACKLE_HIGH = 640.0, CHUCKLE_LOW = 300.0; // Hz
inline constexpr double CACKLE_PUSH = 0.3;
// a bark: falling, the breath pushed
inline constexpr double BARK_HIGH = 330.0, BARK_LOW = 190.0; // Hz
inline constexpr double BARK_PUSH = 0.4;
// a growl: the voice a little above the drone, the folds half closing
inline constexpr double GROWL_ABOVE = 1.25, GROWL_DEPTH = 0.45;
} // namespace grms::didgeridoo
