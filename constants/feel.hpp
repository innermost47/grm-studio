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
} // namespace grms::feel
