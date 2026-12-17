// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// The Feel every instrument shares (modules/feel): the lanes of a part, what its player means to do along it, written
// on a grid in musical time. Choices, not measurements.
#pragma once

namespace grms::feel
{
// the lanes' knots in a quarter note: 10 ms apart at 120 BPM, fine enough for a syllable of a call (8 a second) or a
// vibrato (5.5 Hz) to be drawn, and dividing into sixteenths (12), triplets (16) and eighth triplets (8). GRM Guitar
// refines its Feel lanes on demand up to 24; the studio keeps one grid, twice as fine, for every instrument
inline constexpr int KNOTS_PER_BEAT = 48;

// ---- a recipe's variation (modules/feel/feel_motion.hpp), from GRM Guitar's gesture generator: a smooth, never
// repeating movement in musical time; at a variation of 1 it moves a lane this share of its range either way; its time
// runs this many times as fast as the beats at a smoothness of 0 (rough), this many at 1 (smooth)
inline constexpr double VARIATION_SPAN = 0.15;
inline constexpr double MOTION_ROUGH = 2.0, MOTION_SMOOTH = 0.35;
// the bend of a recipe's shape: x^(2^(BEND_POWER bend)), bend from -1 to 1
inline constexpr double BEND_POWER = 2.0;

// ---- a Feel profile's file (modules/feel/profile_file.hpp): what it says it is, the version of its form, its extension
inline constexpr const char* PROFILE_FORMAT = "GRM Studio Feel profile";
inline constexpr int PROFILE_VERSION = 1;
inline constexpr const char* PROFILE_EXTENSION = ".grmfeel";
// the largest seed a file holds exactly (a JSON number is a double: integers exact up to 2^53)
inline constexpr double LARGEST_SEED = 9007199254740992.0;

// ---- the shapes every instrument offers (modules/feel/common_shapes.hpp)
// "Meter": the weight of each level of the bar (modules/feel/meter_levels.hpp), GRM Guitar's METER_WEIGHTS
inline constexpr double METER_WEIGHTS[] = {1.0, 0.75, 0.55, 0.3, 0.1};
// "Beats", "Offbeats", "Bars": on for this share of a beat
inline constexpr double PULSE_LENGTH = 0.25;
} // namespace grms::feel
