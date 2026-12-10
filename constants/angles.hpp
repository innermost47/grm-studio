// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// Angles: poses and positions are given in degrees (models/pose.hpp, models/spherical_position.hpp), computed in
// radians.
#pragma once

#include <numbers>

namespace grms::angles
{
inline constexpr double RADIANS_PER_DEGREE = std::numbers::pi / 180.0;
inline constexpr double DEGREES_PER_RADIAN = 180.0 / std::numbers::pi;
} // namespace grms::angles
