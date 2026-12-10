// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// From a position around the head (azimuth, elevation, as SOFA gives them) to the listener's axes, and back.
#pragma once

#include <cmath>

#include "constants/angles.hpp"
#include "models/spherical_position.hpp"
#include "models/vector3.hpp"

namespace grms::spherical
{
// the unit vector pointing to `position` (its distance left aside)
inline Vector3 direction_of(const SphericalPosition& position)
{
    const double azimuth = position.azimuth * angles::RADIANS_PER_DEGREE;
    const double elevation = position.elevation * angles::RADIANS_PER_DEGREE;
    return {std::cos(elevation) * std::cos(azimuth), std::cos(elevation) * std::sin(azimuth), std::sin(elevation)};
}

// where `point` is seen from the centre of the head: azimuth in [0, 360), elevation in [-90, 90], distance
inline SphericalPosition position_of(const Vector3& point)
{
    const double distance = std::sqrt(point.x * point.x + point.y * point.y + point.z * point.z);
    if (!(distance > 0.0))
        return {};
    double azimuth = std::atan2(point.y, point.x) / angles::RADIANS_PER_DEGREE;
    if (azimuth < 0.0)
        azimuth += 360.0;
    return {azimuth, std::asin(point.z / distance) / angles::RADIANS_PER_DEGREE, distance};
}
} // namespace grms::spherical
