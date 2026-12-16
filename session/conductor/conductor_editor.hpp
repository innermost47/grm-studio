// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// The changes made to the conductor's cards (GRM Hand Pan's ArrangementEditor, for every instrument): a section added
// (at the end, or at a place), duplicated beside itself, removed, moved; its name, bars, signature, repeats; the part
// an instrument plays in each of its variants, or none; a variant put in a slot or removed, the variant each repeat
// plays; the sections selected and the loop over them. A part an instrument no longer has
// is forgotten by every section (the parts after it move up one); so is an instrument taken away (the ones after it
// move up one).
#pragma once

#include <algorithm>
#include <cstddef>
#include <string>
#include <vector>

#include "constants/parts.hpp"
#include "models/conductor.hpp"
#include "models/section_variant.hpp"

namespace grms
{
class ConductorEditor
{
public:
    // the new section's index; `at` -1: at the end
    static int add(Conductor& conductor, const Section& section, int at = -1)
    {
        const int size = static_cast<int>(conductor.sections.size());
        const int place = at < 0 ? size : std::min(at, size);
        conductor.sections.insert(conductor.sections.begin() + place, section);
        select(conductor, -1, -1);
        return place;
    }

    // a name no section has yet: the first free rehearsal letter, A to Z, then "S" and a number
    static std::string next_name(const Conductor& conductor)
    {
        const auto taken = [&](const std::string& name) {
            return std::any_of(conductor.sections.begin(), conductor.sections.end(),
                               [&](const Section& s) { return s.name == name; });
        };
        for (char letter = 'A'; letter <= 'Z'; ++letter)
            if (!taken(std::string(1, letter)))
                return std::string(1, letter);
        for (std::size_t n = conductor.sections.size() + 1;; ++n)
            if (!taken("S" + std::to_string(n)))
                return "S" + std::to_string(n);
    }

    // a copy of section `index` right after it: its index (-1: none)
    static int duplicate(Conductor& conductor, int index)
    {
        if (!valid(conductor, index))
            return -1;
        const Section copy = conductor.sections[static_cast<std::size_t>(index)];
        return add(conductor, copy, index + 1);
    }

    static void remove(Conductor& conductor, int index)
    {
        if (!valid(conductor, index))
            return;
        conductor.sections.erase(conductor.sections.begin() + index);
        select(conductor, -1, -1);
    }

    // section `from` put at `to` (its index once moved), selected
    static void move(Conductor& conductor, int from, int to)
    {
        if (!valid(conductor, from))
            return;
        const Section section = conductor.sections[static_cast<std::size_t>(from)];
        conductor.sections.erase(conductor.sections.begin() + from);
        to = std::clamp(to, 0, static_cast<int>(conductor.sections.size()));
        conductor.sections.insert(conductor.sections.begin() + to, section);
        select(conductor, to, to);
    }

    // the sections from `first` to `last` selected (in either order; -1: none)
    static void select(Conductor& conductor, int first, int last)
    {
        if (!valid(conductor, first) || !valid(conductor, last))
        {
            conductor.selected_first = conductor.selected_last = -1;
            return;
        }
        conductor.selected_first = std::min(first, last);
        conductor.selected_last = std::max(first, last);
    }

    static void set_loop(Conductor& conductor, bool loop) { conductor.loop = loop; }

    // instrument `instrument` taken away: forgotten by every variant of every section, the ones after it moving up
    static void remove_instrument(Conductor& conductor, std::size_t instrument)
    {
        for (Section& section : conductor.sections)
            for (SectionVariant& variant : section.variants)
                if (instrument < variant.parts.size())
                    variant.parts.erase(variant.parts.begin() + static_cast<std::ptrdiff_t>(instrument));
    }

    static void rename(Conductor& conductor, int index, const std::string& name)
    {
        if (valid(conductor, index))
            conductor.sections[static_cast<std::size_t>(index)].name = name;
    }

    static void set_bars(Conductor& conductor, int index, int bars)
    {
        if (valid(conductor, index))
            conductor.sections[static_cast<std::size_t>(index)].bars = std::clamp(bars, 1, parts::SECTION_BARS_MAX);
    }

    static void set_repeats(Conductor& conductor, int index, int repeats)
    {
        if (valid(conductor, index))
            conductor.sections[static_cast<std::size_t>(index)].repeats =
                std::clamp(repeats, 1, parts::SECTION_REPEATS_MAX);
    }

    static void set_signature(Conductor& conductor, int index, TimeSignature signature)
    {
        if (valid(conductor, index) && signature.numerator > 0 && signature.denominator > 0)
            conductor.sections[static_cast<std::size_t>(index)].signature = signature;
    }

    // the part `instrument` plays in variant `variant` of section `index` (Section::NO_PART: it rests)
    static void set_part(Conductor& conductor, int index, std::size_t instrument, int part, int variant = 0)
    {
        if (!valid(conductor, index))
            return;
        Section& section = conductor.sections[static_cast<std::size_t>(index)];
        if (variant < 0 || variant >= static_cast<int>(section.variants.size()))
            return;
        std::vector<int>& parts = section.variants[static_cast<std::size_t>(variant)].parts;
        if (parts.size() <= instrument)
            parts.resize(instrument + 1, Section::NO_PART);
        parts[instrument] = std::max(part, Section::NO_PART);
    }

    // `variant` put on section `index` in its slot `slot` (a new one at the end, while there is room); the slot, or -1
    static int set_variant(Conductor& conductor, int index, int slot, const SectionVariant& variant)
    {
        if (!valid(conductor, index))
            return -1;
        std::vector<SectionVariant>& variants = conductor.sections[static_cast<std::size_t>(index)].variants;
        const int count = static_cast<int>(variants.size());
        if (slot >= 0 && slot < count)
        {
            variants[static_cast<std::size_t>(slot)] = variant;
            return slot;
        }
        if (count >= parts::SECTION_VARIANTS_MAX)
            return -1;
        variants.push_back(variant);
        return count;
    }

    // variant `variant` of section `index` removed (never the last one left): the repeats that played it play A, those
    // playing a later one follow it
    static void remove_variant(Conductor& conductor, int index, int variant)
    {
        if (!valid(conductor, index))
            return;
        Section& section = conductor.sections[static_cast<std::size_t>(index)];
        if (section.variants.size() <= 1 || variant < 0 || variant >= static_cast<int>(section.variants.size()))
            return;
        section.variants.erase(section.variants.begin() + variant);
        for (int& played : section.order)
            played = played == variant ? 0 : played > variant ? played - 1 : played;
    }

    // repeat `repeat` of section `index` plays its variant `variant`
    static void set_order(Conductor& conductor, int index, int repeat, int variant)
    {
        if (!valid(conductor, index))
            return;
        Section& section = conductor.sections[static_cast<std::size_t>(index)];
        if (repeat < 0 || repeat >= parts::SECTION_REPEATS_MAX || variant < 0 ||
            variant >= static_cast<int>(section.variants.size()))
            return;
        if (static_cast<int>(section.order.size()) <= repeat)
            section.order.resize(static_cast<std::size_t>(repeat) + 1, 0);
        section.order[static_cast<std::size_t>(repeat)] = variant;
    }

    // where section `index` is once section `from` is moved to `to`
    static int after_move(int index, int from, int to)
    {
        if (index == from)
            return to;
        if (from < index && index <= to)
            return index - 1;
        if (to <= index && index < from)
            return index + 1;
        return index;
    }

    // where section `index` is once section `removed` is removed (-1: it was)
    static int after_remove(int index, int removed)
    {
        return index == removed ? -1 : index > removed ? index - 1 : index;
    }

    // where section `index` is once a section is put at `at`
    static int after_insert(int index, int at) { return index >= at ? index + 1 : index; }

    // part `part` of `instrument` removed: the sections playing it rest, those playing a later one follow it
    static void forget_part(Conductor& conductor, std::size_t instrument, int part)
    {
        for (Section& section : conductor.sections)
            for (SectionVariant& variant : section.variants)
            {
                if (instrument >= variant.parts.size())
                    continue;
                int& played = variant.parts[instrument];
                if (played == part)
                    played = Section::NO_PART;
                else if (played > part)
                    --played;
            }
    }

private:
    static bool valid(const Conductor& conductor, int index)
    {
        return index >= 0 && index < static_cast<int>(conductor.sections.size());
    }
};
} // namespace grms
