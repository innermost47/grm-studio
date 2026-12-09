// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// Values given at octave centres (the lowest one given, each next one an octave up), read at any frequency: the smooth
// curve of kit/monotone_cubic.hpp through them in log frequency, held below the lowest and above the highest.
#pragma once

#include <cmath>
#include <span>

#include "kit/monotone_cubic.hpp"

namespace grms
{
class OctaveCurve
{
public:
    static double at(std::span<const double> values, double lowest_centre, double frequency)
    {
        if (frequency <= 0.0)
            return values.front();
        return MonotoneCubic::at(values, std::log2(frequency / lowest_centre));
    }
};
} // namespace grms
