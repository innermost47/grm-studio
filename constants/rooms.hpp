// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// Rooms: the bands their surfaces are measured in and the time after which their reflections are heard as a diffuse
// tail. Sources:
//   [V08]   M. Vorlaender, "Auralization: Fundamentals of Acoustics, Modelling, Simulation, Algorithms and Acoustic
//           Virtual Reality", Springer, 2008, annex (absorption coefficients, constants/room_materials.hpp).
//   [LKW12] A. Lindau, L. Kosanke, S. Weinzierl, "Perceptual Evaluation of Model- and Signal-Based Predictors of the
//           Mixing Time in Binaural Room Impulse Responses", J. Audio Eng. Soc. 60(11), pp. 887-898, 2012,
//           doi:10.14279/depositonce-15236 (read on 09/12/2026). Regressions on nine rooms judged with dynamic
//           binaural synthesis by ten expert listeners.
//   [ISO3382] ISO 3382-1:2009, "Acoustics - Measurement of room acoustic parameters - Part 1: Performance spaces",
//           annex A: the single-number reverberation time is the mean of the 500 Hz and 1 kHz octave bands.
#pragma once

#include <array>
#include <cstddef>

#include "models/vector3.hpp"

namespace grms::rooms
{
// ---- surfaces: the published tables give octave bands from 125 Hz to 8 kHz (sometimes to 4 kHz only) [V08]. Between
// two centres a coefficient follows a smooth monotone curve in log frequency (scene/room/room_absorption.hpp); below
// the first and above the last measured band, the nearest measured value is held.
inline constexpr std::size_t TABLE_BANDS = 7;
inline constexpr std::array<double, TABLE_BANDS> TABLE_BAND_CENTRES{125.0, 250.0, 500.0, 1000.0,
                                                                    2000.0, 4000.0, 8000.0}; // Hz

// ---- one number for a room's reverberation time, as it is told: the mean of these two octave bands [ISO3382]
inline constexpr std::array<double, 2> MID_BANDS{500.0, 1000.0}; // Hz

inline constexpr std::size_t FACES = 6; // a shoebox's (models/room_face.hpp)
inline constexpr std::size_t AXES = 3;

// ---- the smallest room a shoebox can be made: the smallest main room of a decent home in French law (decree
// No. 2002-120 of 30 January 2002, art. 4: at least 9 m2 under at least 2.20 m), as a 3 m square. The largest is the
// one the tail is allocated for (constants/room_tail.hpp, LARGEST_ROOM)
inline constexpr Vector3 SMALLEST_ROOM{3.0, 3.0, 2.2}; // m

// ---- perceptual mixing time t_mp95 [LKW12] eq. (14): the time after which 95 % of the expert listeners no longer
// hear the reflections as distinct from a diffuse tail, best predicted by the volume (R^2 = 78.7 %). The paper gives
// it to guarantee "a perceptively perfect, close-to-authentic simulation"; the average listener's t_mp50 (eq. (12),
// 20 V/S + 12 ms) is shorter.
inline constexpr double MIXING_TIME_PER_VOLUME = 0.0117e-3; // s per m3
inline constexpr double MIXING_TIME_INTERCEPT = 50.1e-3;    // s
} // namespace grms::rooms
