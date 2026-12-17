// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// The shapes a didgeridoo part's recipes can write (instruments/didgeridoo/didgeridoo_shapes.hpp), in musical time:
// the gestures of the listening performance of 16b' (tools/render_didgeridoo.cpp), played there at 120 BPM, a beat
// of 0.5 s. Choices heard by Anthony, not measurements.
#pragma once

#include <array>

namespace grms::didgeridoo
{
// Breath accents: a push at each of their places in the beat, fading over this share of a beat (80 ms at 120 BPM), or
// sooner when the next comes first: "Accents" on the beat, "Offbeat accents" between, "Eighth accents" on both,
// "Triplet accents" on each third, "Shuffle accents" on the first and last thirds, "Sixteenth accents" on each quarter
inline constexpr double ACCENT_DECAY_BEATS = 0.16;
inline constexpr std::array<double, 1> ACCENTS_ON_BEAT{0.0};
inline constexpr std::array<double, 1> ACCENTS_OFFBEAT{0.5};
inline constexpr std::array<double, 2> ACCENTS_EIGHTHS{0.0, 0.5};
inline constexpr std::array<double, 3> ACCENTS_TRIPLETS{0.0, 1.0 / 3.0, 2.0 / 3.0};
inline constexpr std::array<double, 2> ACCENTS_SHUFFLE{0.0, 2.0 / 3.0};
inline constexpr std::array<double, 4> ACCENTS_SIXTEENTHS{0.0, 0.25, 0.5, 0.75};
// Vowel "Di-ri": the tongue on each quarter of a beat, high, low, half, low ("di-ri-di-ri"), gliding from one to the
// next over this share of a beat (25 ms at 120 BPM)
inline constexpr std::array<double, 4> GROOVE_TONGUE{0.9, 0.15, 0.6, 0.2};
// Vowel "Di-ri triplets": the tongue on each third of a beat, high, low, half ("di-ri-di")
inline constexpr std::array<double, 3> GROOVE_TRIPLET_TONGUE{0.9, 0.15, 0.6};
inline constexpr double GLIDE_BEATS = 0.05;
// Voice "Syllables": a burst on each quarter of a beat (a kookaburra's cackle, 8 a second), sounding this share of it
inline constexpr double SYLLABLE_OPEN = 0.7;
// Voice and Pitch "Barks": a bark at each beat this share of a beat long (0.18 s at 120 BPM), falling
inline constexpr double BARK_BEATS = 0.36;
// Pitch "Howl": up over the first third of the zone, held to 60 % of it, falling to this share of the climb (a dingo:
// 170 Hz to 560 Hz, settling at 250 Hz)
inline constexpr double HOWL_RISE = 1.0 / 3.0, HOWL_HOLD = 0.6, HOWL_SETTLE = 0.32;
// Pitch "Climb and fall": the top this far along the zone (a kookaburra's cackle, then its chuckle)
inline constexpr double CACKLE_TOP = 0.55;
// Nose "Bar end": breathing in over the bar's last share of a beat (0.2 s at 120 BPM, a breath [T06])
inline constexpr double INHALE_BEATS = 0.4;
} // namespace grms::didgeridoo
