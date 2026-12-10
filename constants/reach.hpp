// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// How long a hand takes from one target to the next. Sources:
//   [F54]   P. M. Fitts, "The information capacity of the human motor system in controlling the amplitude of
//           movement", J. Exp. Psychol. 47(6), 381-391 (1954): reciprocal tapping, a stylus struck alternately on
//           two plates, as fast and as accurately as possible; amplitudes A of 2 to 16 in, widths W of 0.25 to 2 in,
//           indices of difficulty of 1 to 7 bits; mean movement times of 180 to 731 ms.
//   [MK92]  I. S. MacKenzie, "Fitts' law as a research and design tool in human-computer interaction",
//           Human-Computer Interaction 7, 91-139 (1992), equation 7, [F54]'s 1 oz stylus data:
//           "MT = 12.8 + 94.7 ID" (ms), ID = log2(2A / W), r = .9831.
// A hand moving from a tone field to another is a reciprocal tap of the arm and the hand: A the distance between the
// fields' centres, W the width of the field aimed at.
#pragma once

namespace grms::reach
{
// ---- Fitts' law on [F54]'s 1 oz stylus [MK92]: MT = a + b log2(2A / W)
inline constexpr double FITTS_INTERCEPT = 12.8e-3; // s
inline constexpr double FITTS_SLOPE = 94.7e-3;     // s per bit
// the indices [F54] measured; below 1 bit the law is extrapolated (shorter than a finger's tap [H24]: never binding)
inline constexpr double FITTS_INDEX_MIN = 1.0; // bit
inline constexpr double FITTS_INDEX_MAX = 7.0; // bit
} // namespace grms::reach
