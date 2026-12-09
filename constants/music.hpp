// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// The conventions notes are written and tuned by. Sources:
//   [ISO16]  ISO 16:1975, "Acoustics - Standard tuning frequency (Standard musical pitch)": A4 at 440 Hz.
#pragma once

namespace grms::music
{
inline constexpr double CONCERT_PITCH = 440.0;   // Hz, A4 [ISO16]
inline constexpr int CONCERT_PITCH_NOTE = 69;    // MIDI number of A4
inline constexpr double SEMITONES_PER_OCTAVE = 12.0; // equal temperament

// the notes a scale holds at most
inline constexpr int MAX_SCALE_NOTES = 12;
} // namespace grms::music
