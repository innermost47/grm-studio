// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// How the interface writes the music's measures: a signature "6/8", a length "1 bar", "4 bars".
#pragma once

#include <juce_core/juce_core.h>

#include "models/time_signature.hpp"

namespace grms::ui
{
class MusicText
{
public:
    static juce::String signature(TimeSignature signature)
    {
        return juce::String(signature.numerator) + "/" + juce::String(signature.denominator);
    }

    static juce::String bars(int bars) { return juce::String(bars) + (bars == 1 ? " bar" : " bars"); }
};
} // namespace grms::ui
