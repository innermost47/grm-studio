// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// How the interface names an instrument of the session: its own name, then its scale when it is a maker's
// ("Hand pan 1 · D Kurd", instruments/handpan/scale_finder.hpp); what it plays now, over it in the room (Anthony,
// 16/12/2026): the card and its part while the piece plays ("Verse · Groove", or "rest"), its scale when it stops.
#pragma once

#include <cstddef>
#include <string>
#include <vector>

#include <juce_core/juce_core.h>

#include "instruments/handpan/scale_finder.hpp"
#include "models/conductor.hpp"
#include "models/handpan/placed_hand_pan.hpp"
#include "models/now_playing.hpp"

namespace grms::ui
{
class InstrumentName
{
public:
    static juce::String of(const handpan::PlacedHandPan& pan)
    {
        const std::string scale = handpan::ScaleFinder::name(pan.settings.notes);
        const juce::String name = juce::String::fromUTF8(pan.name.c_str());
        return scale.empty() ? name : joined(name, juce::String(scale));
    }

    // what instrument `instrument` of `pans` plays now, in `conductor` (the user's: its cards' names)
    static juce::String state(const std::vector<handpan::PlacedHandPan>& pans, std::size_t instrument,
                              const Conductor& conductor, const NowPlaying& now)
    {
        const handpan::PlacedHandPan& pan = pans.at(instrument);
        const RepeatSpan* repeat = now.repeat();
        if (repeat == nullptr || repeat->section >= static_cast<int>(conductor.sections.size()))
            return juce::String(handpan::ScaleFinder::name(pan.settings.notes));
        const Section& section = conductor.sections[static_cast<std::size_t>(repeat->section)];
        const int part = section.part_of(instrument, repeat->variant);
        if (part < 0 || part >= static_cast<int>(pan.parts.size()))
            return "rest";
        return joined(juce::String::fromUTF8(section.name.c_str()),
                      juce::String::fromUTF8(pan.parts[static_cast<std::size_t>(part)].name.c_str()));
    }

private:
    static juce::String joined(const juce::String& first, const juce::String& then)
    {
        return first + juce::String::fromUTF8(" \xc2\xb7 ") + then;
    }
};
} // namespace grms::ui
