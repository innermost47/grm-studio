// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// The values a didgeridoo part's lanes take (instruments/didgeridoo/didgeridoo_lanes.hpp).
#pragma once

namespace grms::didgeridoo
{
// Breath: the player's own breath at 1 (the lungs' pressure the lips were solved with), accents and calls above it.
// The listening performance of 16b' reached about 2 at a bark pushed while the cheeks squeezed: the lane stops there
// (a choice)
inline constexpr double BREATH_MOST = 2.0;
// Lips: from lipped down to tightened around the drone, a fraction of the lips' tension; lipped down 3 % under a
// howl's top in the listening performance [W24] (a choice)
inline constexpr double LIPS_BEND = 0.03;
// Pitch: semitones over the drone. A man's voice lies from 78 to 698 Hz [HDP71] (constants/didgeridoo/player.hpp),
// 44 semitones over the lowest drone measured (55 Hz [T06]); an octave under the drone is kept for a voice sung low on
// a high drone, then held to the man's phonation. A blank part sings a fifth above, as [W24]'s example does (106 Hz
// over 71 Hz: 6.9 semitones)
inline constexpr double PITCH_LOWEST = -12.0, PITCH_HIGHEST = 44.0, PITCH_NEUTRAL = 7.0;
// Vowel: where a blank part holds the tongue, halfway (a choice)
inline constexpr double VOWEL_NEUTRAL = 0.5;
} // namespace grms::didgeridoo
