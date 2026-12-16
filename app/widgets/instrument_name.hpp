// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// How the interface names an instrument of the session: "Hand pan 1 · D Kurd", the scale named from its notes when
// it is a maker's (instruments/handpan/scale_finder.hpp).
#pragma once

#include <cstddef>
#include <string>

#include <juce_core/juce_core.h>

#include "instruments/handpan/scale_finder.hpp"
#include "models/handpan/placed_hand_pan.hpp"

namespace grms::ui
{
class InstrumentName
{
public:
    // the hand pan `index` of the session
    static juce::String of(const handpan::PlacedHandPan& pan, std::size_t index)
    {
        const std::string scale = handpan::ScaleFinder::name(pan.settings.notes);
        const juce::String name = "Hand pan " + juce::String(index + 1);
        return scale.empty() ? name : name + juce::String::fromUTF8(" \xc2\xb7 ") + juce::String(scale);
    }
};
} // namespace grms::ui
