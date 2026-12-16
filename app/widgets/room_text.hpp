// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// How the interface writes a room's measures: a length "2.8 m" (whole metres without decimals), a size
// "8 × 6 × 2.8 m", a volume "134 m³", a reverberation time "T60 0.40 s".
#pragma once

#include <cmath>

#include <juce_core/juce_core.h>

#include "models/vector3.hpp"

namespace grms::ui
{
class RoomText
{
public:
    static juce::String number(double metres)
    {
        return juce::String(metres, metres == std::floor(metres) ? 0 : 1);
    }

    static juce::String metres(double metres) { return number(metres) + " m"; }

    static juce::String size(const Vector3& size)
    {
        const juce::String times = juce::String::fromUTF8(" \xc3\x97 ");
        return number(size.x) + times + number(size.y) + times + metres(size.z);
    }

    static juce::String volume(double cubic_metres)
    {
        return juce::String(static_cast<int>(std::lround(cubic_metres))) + juce::String::fromUTF8(" m\xc2\xb3");
    }

    static juce::String reverb(double seconds) { return "T60 " + juce::String(seconds, 2) + " s"; }
};
} // namespace grms::ui
