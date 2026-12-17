// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// How the interface names an instrument of the session: its own name, then what tells it apart from others of its kind
// (a hand pan: its scale when it is a maker's, "Hand pan 1 · D Kurd", instruments/handpan/scale_finder.hpp; a
// didgeridoo: its length, and the termites when they ate it, "Didgeridoo 1 · 1.50 m, termite-eaten"); what it
// plays now, over it in the room (Anthony, 16/12/2026): the card and its part while the piece plays ("Verse · Groove",
// or "rest"), what tells it apart when it stops.
#pragma once

#include <cstddef>
#include <string>
#include <variant>
#include <vector>

#include <juce_core/juce_core.h>

#include "instruments/handpan/scale_finder.hpp"
#include "models/conductor.hpp"
#include "models/didgeridoo/didgeridoo_body.hpp"
#include "models/now_playing.hpp"
#include "models/placed_instrument.hpp"
#include "session/parts/part_list_editor.hpp"

namespace grms::ui
{
class InstrumentName
{
public:
    static juce::String of(const PlacedInstrument& instrument)
    {
        const std::string told = described(instrument.body);
        const juce::String name = juce::String::fromUTF8(instrument.name.c_str());
        return told.empty() ? name : joined(name, juce::String(told));
    }

    // what instrument `instrument` of `instruments` plays now, in `conductor` (the user's: its cards' names)
    static juce::String state(const std::vector<PlacedInstrument>& instruments, std::size_t instrument,
                              const Conductor& conductor, const NowPlaying& now)
    {
        const InstrumentBody& body = instruments.at(instrument).body;
        const RepeatSpan* repeat = now.repeat();
        if (repeat == nullptr || repeat->section >= static_cast<int>(conductor.sections.size()))
            return juce::String(described(body));
        const Section& section = conductor.sections[static_cast<std::size_t>(repeat->section)];
        const int part = section.part_of(instrument, repeat->variant);
        if (part < 0 || part >= PartListEditor::count(body))
            return "rest";
        return joined(juce::String::fromUTF8(section.name.c_str()),
                      juce::String::fromUTF8(PartListEditor::name(body, part).c_str()));
    }

    // what tells the instrument apart from others of its kind ("" for a hand pan of no known scale)
    static std::string described(const InstrumentBody& body)
    {
        return std::visit([](const auto& b) { return described_by(b); }, body);
    }

private:
    static std::string described_by(const handpan::HandPanBody& pan)
    {
        return handpan::ScaleFinder::name(pan.settings.notes);
    }

    static std::string described_by(const didgeridoo::DidgeridooBody& didgeridoo)
    {
        const std::string length = juce::String(didgeridoo.design.length, 2).toStdString() + " m";
        return didgeridoo.wall == didgeridoo::BoreWall::termite ? length + ", termite-eaten" : length;
    }

    static juce::String joined(const juce::String& first, const juce::String& then)
    {
        return first + juce::String::fromUTF8(" \xc2\xb7 ") + then;
    }
};
} // namespace grms::ui
