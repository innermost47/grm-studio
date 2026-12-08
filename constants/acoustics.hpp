// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// The acoustics every body shares: how a neck radiates, how a vibrating part is integrated over the sphere, where the
// Helmholtz network starts from. Sources:
//   [KF00]  L. E. Kinsler, A. R. Frey et al., "Fundamentals of Acoustics", 4th ed. (2000), Helmholtz resonator.
#pragma once

#include <numbers>

namespace grms::acoustics
{
// the radiation of a Helmholtz neck [KF00]: Q = r sqrt(V (L'/S)^3), r = 2 pi for a flanged opening, 4 pi for an
// unflanged one
inline constexpr double NECK_RADIATION_FLANGED = 2.0 * std::numbers::pi;
inline constexpr double NECK_RADIATION_UNFLANGED = 4.0 * std::numbers::pi;

// the sphere a multipole's energy is averaged over: resolves kd up to ~40 (a handpan field reaches ~4 at 4 kHz)
inline constexpr int RADIATION_THETA_STEPS = 128;
inline constexpr int RADIATION_PHI_STEPS = 256;

// where the Helmholtz network starts from: not data, a starting point. The network is log-linear and reaches the same
// solution from any positive start, to the last bit or so: these values are kept so that every vessel solves the same
// way, release after release.
inline constexpr double HELMHOLTZ_START_SPEED_OF_SOUND = 343.0; // m/s
inline constexpr double HELMHOLTZ_START_VOLUME = 0.02;          // m3
inline constexpr double HELMHOLTZ_START_SHAPE = 0.4;
inline constexpr double HELMHOLTZ_START_NECK_CONDUCTANCE = 0.05; // m
inline constexpr double HELMHOLTZ_START_NECK_RADIATION = 9.0;
inline constexpr double HELMHOLTZ_START_QUALITY_FACTOR = 50.0;
inline constexpr double HELMHOLTZ_START_T60 = 1.0; // s
} // namespace grms::acoustics
