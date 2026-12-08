// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once

#include "models/measured.hpp"

namespace grms
{
// a closed body of air with one opening, as far as it is published: its diameter and height, the bounds of its shape
// factor s (V = s D^2 H, between the simplest shapes the body lies between), and the bounds of its neck's radiation r
// (constants/acoustics.hpp: flanged, unflanged)
struct HelmholtzVessel
{
    Measured diameter; // m
    Measured height;   // m
    double shape_low = 0.0, shape_high = 0.0;
    double neck_radiation_low = 0.0, neck_radiation_high = 0.0;
};
} // namespace grms
