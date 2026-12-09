// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// The scene's conventions and choices. None is a measurement: the reference distance is a convention every source
// follows, the others are settings to tune by ear and by the real-time budget (ticket 10).
#pragma once

#include <algorithm>
#include <cstddef>

#include "constants/hrtf.hpp"

namespace grms::scene
{
// a source gives its free-field pressure this far away on its axis; the scene scales it by this distance over the
// distance it travels (spherical spreading)
inline constexpr double SOURCE_REFERENCE_DISTANCE = 1.0; // m

// closer than this, the spreading is held at its value here: inside the near field the measured heads (1.2 m) are
// not right anyway (to settle in lot 4 of ticket 09)
inline constexpr double MIN_PATH_DISTANCE = 0.25; // m

// the longest response a path convolves: the longest head the studio ships (SADIE II at 96 kHz)
inline constexpr std::size_t PATH_MAX_TAPS = std::ranges::max(hrtf::SADIE2_LENGTHS);

// a new path (a source or the listener moved) glides in over this time: its response crossfades, its delay slides
inline constexpr double PATH_FADE_SECONDS = 0.02; // s

// a scene in motion rendered offline (scene/moving_scene_render.hpp) is designed again this often: as the solver
// worker would, every audio block of a few milliseconds at most
inline constexpr double OFFLINE_REDESIGN_SECONDS = 0.01; // s

// the transform that weights a head's response by the path is this many times longer than the response
inline constexpr std::size_t PATH_TRANSFORM_FACTOR = 4;

// averages over every direction (a diffuse field at the ears, a source's radiated power) take this many points of
// the sphere (scene/geometry/sphere_sampling.hpp): about four per direction of the densest head shipped (SADIE II)
inline constexpr std::size_t SPHERE_SAMPLES = 32768;
} // namespace grms::scene
