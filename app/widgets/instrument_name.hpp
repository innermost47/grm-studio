// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// How the interface names an instrument of the session: its own name, then its scale when it is a maker's
// ("Hand pan 1 · D Kurd", instruments/handpan/scale_finder.hpp).
#pragma once

#include <string>

#include <juce_core/juce_core.h>

#include "instruments/handpan/scale_finder.hpp"
#include "models/handpan/placed_hand_pan.hpp"

namespace grms::ui
{
class InstrumentName
{
public:
    static juce::String of(const handpan::PlacedHandPan& pan)
    {
        const std::string scale = handpan::ScaleFinder::name(pan.settings.notes);
        const juce::String name = juce::String::fromUTF8(pan.name.c_str());
        return scale.empty() ? name : name + juce::String::fromUTF8(" \xc2\xb7 ") + juce::String(scale);
    }
};
} // namespace grms::ui
