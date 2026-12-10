// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// What MIDI 1.0 fixes.
#pragma once

namespace grms::midi
{
// notes 0-127
inline constexpr int NOTES = 128;

// note-on velocities 0-127 (0 is a note-off)
inline constexpr int VELOCITIES = 128;

// the pitch wheel: 14 bits, 0x2000 its centre (at rest)
inline constexpr int PITCH_WHEEL_CENTRE = 8192;
inline constexpr int PITCH_WHEEL_MAX = 16383;

// a controller's value: 7 bits; controller 1, the modulation wheel
inline constexpr int CONTROLLER_MAX = 127;
inline constexpr int MODULATION_WHEEL = 1;
} // namespace grms::midi
