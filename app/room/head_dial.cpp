// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "app/room/head_dial.hpp"

#include <cmath>

#include "constants/angles.hpp"

namespace grms::ui
{
float HeadDial::facing(double yaw) { return static_cast<float>(-yaw * angles::RADIANS_PER_DEGREE); }

double HeadDial::yaw_toward(juce::Point<float> offset)
{
    const double clockwise = std::atan2(static_cast<double>(offset.x), static_cast<double>(-offset.y));
    return -clockwise * angles::DEGREES_PER_RADIAN;
}
} // namespace grms::ui
