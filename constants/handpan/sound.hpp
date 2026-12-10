// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// The hand pan as the audio thread holds it, and where it is heard. The listening choices (distance, full scale,
// stereo width) are choices, not measurements: they are Anthony's to tune by ear, until the room (the scene) places the
// listener.
#pragma once

#include <cstddef>

namespace grms::handpan
{
// ---- the modes of a field: its three tuned ones, then the untuned
inline constexpr int TUNED_MODES = 3;
inline constexpr int FIELD_MODES = 5;
inline constexpr auto FIELD_MODE_COUNT = static_cast<std::size_t>(FIELD_MODES); // as arrays are sized

// ---- the instrument's size in the audio thread: fixed, so that nothing is allocated there
inline constexpr int MAX_FIELDS = 16;
inline constexpr int MAX_COUPLINGS = 192;
// the hand pans one player plays at once (artists set two or three around them, Anthony 10/12/2026)
inline constexpr int MAX_PANS_PER_PLAYER = 4;

// ---- the listener
inline constexpr double LISTENING_DISTANCE = 1.0;   // m
inline constexpr double FULL_SCALE_PRESSURE = 1.0;  // Pa at full scale: 94 dB SPL
inline constexpr double STEREO_WIDTH_DEFAULT = 0.6; // how far apart the fields sound, 0 to 1

// ---- the finger's click above the modes rings out over this many periods of the field's highest mode
inline constexpr double CLICK_TAIL_PERIODS = 4.0;

// ---- a field this close to the middle (instruments/handpan/stereo_layout.hpp) is on neither side, struck by either
// hand: the ding, the field in front of the player, the one at the back (GRM Hand Pan)
inline constexpr double CENTRE_POSITION_TOLERANCE = 1e-6;
} // namespace grms::handpan
