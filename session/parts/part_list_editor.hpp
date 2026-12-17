// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// What the roll and the cards change to an instrument's list of parts, whatever its kind (models/instrument_body.hpp):
// a new part (blank, in a signature, as its kind writes one), a part duplicated right after itself, renamed, removed,
// another's content taken. The conductor's sections name parts by their place in the list: a part removed, the
// sections that played it rest and those playing a later one follow it (session/conductor/conductor_editor.hpp); a
// part duplicated is put at the end, so that no section changes.
#pragma once

#include <cstddef>
#include <string>
#include <variant>
#include <vector>

#include "instruments/didgeridoo/didgeridoo_lanes.hpp"
#include "instruments/handpan/pattern_editor.hpp"
#include "models/conductor.hpp"
#include "models/didgeridoo/didgeridoo_part.hpp"
#include "models/handpan/hand_pan_part.hpp"
#include "models/instrument_body.hpp"
#include "models/time_signature.hpp"
#include "session/conductor/conductor_editor.hpp"

namespace grms
{
class PartListEditor
{
public:
    static int count(const InstrumentBody& body)
    {
        return std::visit([](const auto& b) { return static_cast<int>(b.parts.size()); }, body);
    }

    // the name of part `index` ("" when there is none)
    static std::string name(const InstrumentBody& body, int index)
    {
        return std::visit([index](const auto& b) { return valid(b.parts, index) ? at(b.parts, index).name : ""; },
                          body);
    }

    // how many beats part `index` lasts (0 when there is none)
    static double beats(const InstrumentBody& body, int index)
    {
        return std::visit([index](const auto& b) { return valid(b.parts, index) ? beats_of(at(b.parts, index)) : 0.0; },
                          body);
    }

    // the name a new part takes: "Part N", N the first not taken
    static std::string next_name(const InstrumentBody& body)
    {
        return std::visit(
            [](const auto& b) {
                for (std::size_t n = b.parts.size() + 1;; ++n)
                {
                    const std::string name = "Part " + std::to_string(n);
                    if (!taken(b.parts, name))
                        return name;
                }
            },
            body);
    }

    // a blank part of one bar of `signature` at the end; its index
    static int add(InstrumentBody& body, TimeSignature signature)
    {
        const std::string named = next_name(body);
        return std::visit(
            [&](auto& b) {
                b.parts.push_back(blank(b.parts, named, signature));
                return static_cast<int>(b.parts.size()) - 1;
            },
            body);
    }

    // part `index` again at the end, named after it ("Groove copy"); its index, or -1
    static int duplicate(InstrumentBody& body, int index)
    {
        return count(body) > index && index >= 0 ? copy_as(body, index, name(body, index) + " copy") : -1;
    }

    // part `index` again at the end, named `name` ("Groove B"; "Groove B 2" when taken); its index, or -1
    static int copy_as(InstrumentBody& body, int index, const std::string& name)
    {
        return std::visit(
            [&](auto& b) {
                if (!valid(b.parts, index))
                    return -1;
                auto copy = at(b.parts, index);
                copy.name = name;
                for (int n = 2; taken(b.parts, copy.name); ++n)
                    copy.name = name + " " + std::to_string(n);
                b.parts.push_back(std::move(copy));
                return static_cast<int>(b.parts.size()) - 1;
            },
            body);
    }

    static void rename(InstrumentBody& body, int index, const std::string& name)
    {
        std::visit(
            [&](auto& b) {
                if (valid(b.parts, index) && !name.empty())
                    at(b.parts, index).name = name;
            },
            body);
    }

    // part `to` made what part `from` plays, keeping its name
    static void take_content(InstrumentBody& body, int to, int from)
    {
        std::visit(
            [&](auto& b) {
                if (!valid(b.parts, to) || !valid(b.parts, from) || to == from)
                    return;
                const std::string kept = at(b.parts, to).name;
                at(b.parts, to) = at(b.parts, from);
                at(b.parts, to).name = kept;
            },
            body);
    }

    // part `index` of `instrument` removed, the conductor's sections following
    static void remove(InstrumentBody& body, Conductor& conductor, std::size_t instrument, int index)
    {
        const bool removed = std::visit(
            [&](auto& b) {
                if (!valid(b.parts, index))
                    return false;
                b.parts.erase(b.parts.begin() + index);
                return true;
            },
            body);
        if (removed)
            ConductorEditor::forget_part(conductor, instrument, index);
    }

private:
    static handpan::HandPanPart blank(const std::vector<handpan::HandPanPart>&, const std::string& name,
                                      TimeSignature signature)
    {
        return {name, handpan::PatternEditor::blank(signature, 1)};
    }

    static double beats_of(const handpan::HandPanPart& part) { return part.pattern.length_beats(); }

    // a didgeridoo's: one bar of its Feel lanes, the drone held (instruments/didgeridoo/didgeridoo_lanes.hpp)
    static didgeridoo::DidgeridooPart blank(const std::vector<didgeridoo::DidgeridooPart>&, const std::string& name,
                                            TimeSignature signature)
    {
        return didgeridoo::DidgeridooLanes::blank(name, signature, 1);
    }

    static double beats_of(const didgeridoo::DidgeridooPart& part)
    {
        return didgeridoo::DidgeridooLanes::beats(part.signature, part.bars);
    }

    template <class Parts>
    static bool valid(const Parts& parts, int index)
    {
        return index >= 0 && index < static_cast<int>(parts.size());
    }

    template <class Parts>
    static auto at(Parts& parts, int index) -> decltype(parts[0]) // const or not, as `parts` is
    {
        return parts[static_cast<std::size_t>(index)];
    }

    template <class Parts>
    static bool taken(const Parts& parts, const std::string& name)
    {
        for (const auto& p : parts)
            if (p.name == name)
                return true;
        return false;
    }
};
} // namespace grms
