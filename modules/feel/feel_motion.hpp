// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// A smooth movement that never repeats, in musical time (from GRM Guitar's FeelGenerator::movement): three sines of
// incommensurate periods, the fastest wavering in phase, about -1 to 1. A phase moves along the same movement.
#pragma once

#include <cmath>

namespace grms::feel
{
class FeelMotion
{
public:
    static double at(double time, double phase = 0.0)
    {
        const double x = time + phase;
        return 0.50 * std::sin(0.73 * x) + 0.32 * std::sin(1.619 * x + 0.4) +
               0.18 * std::sin(3.117 * x + std::sin(0.33 * x));
    }
};
} // namespace grms::feel
