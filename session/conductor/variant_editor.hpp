// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// The variants of a card (Anthony, 16/12/2026): a variant made takes up the parts of the one it comes from, copied, so
// that it is changed alone ("Groove" played in A, a copy "Groove B" in B); a variant copied onto another slot replaces
// what that slot played: a part only that slot plays takes the copied part's hits in place (no part left over), another
// gets a copy. A rest stays a rest. The copies are put at the end of each instrument's
// parts (session/parts/part_list_editor.hpp): no other card changes.
#pragma once

#include <cstddef>
#include <string>

#include "constants/parts.hpp"
#include "models/composition.hpp"
#include "models/section_variant.hpp"
#include "session/conductor/conductor_editor.hpp"
#include "session/parts/part_list_editor.hpp"

namespace grms
{
class VariantEditor
{
public:
    // the letter of variant `variant`: A, B, C, D
    static std::string letter(int variant) { return std::string(1, static_cast<char>('A' + variant)); }

    // a part's name without the letter of the variant it was copied for ("Groove B" -> "Groove")
    static std::string base_name(const std::string& name)
    {
        const std::size_t n = name.size();
        if (n > 2 && name[n - 2] == ' ' && name[n - 1] >= 'A' && name[n - 1] < 'A' + parts::SECTION_VARIANTS_MAX)
            return name.substr(0, n - 2);
        return name;
    }

    // variant `from` of section `section` copied, its parts with it, onto slot `to` (a new variant at the end when
    // `to` is past the last, while there is room); the slot, or -1
    static int copy(Composition& composition, int section, int from, int to)
    {
        Conductor& conductor = composition.conductor;
        if (section < 0 || section >= static_cast<int>(conductor.sections.size()))
            return -1;
        const Section& source = conductor.sections[static_cast<std::size_t>(section)];
        const int count = static_cast<int>(source.variants.size());
        if (from < 0 || from >= count || to == from || (to >= count && count >= parts::SECTION_VARIANTS_MAX))
            return -1;
        const int slot = to >= 0 && to < count ? to : count;
        SectionVariant copied;
        for (std::size_t instrument = 0; instrument < composition.parts.size(); ++instrument)
        {
            const int part = source.part_of(instrument, from);
            PartListEditor::Parts& parts = composition.parts[instrument];
            if (part < 0 || part >= static_cast<int>(parts.size()))
            {
                copied.parts.push_back(Section::NO_PART);
                continue;
            }
            const int replaced = source.part_of(instrument, slot);
            if (replaced >= 0 && replaced < static_cast<int>(parts.size()) && replaced != part &&
                players(conductor, instrument, replaced) == 1)
            {
                parts[static_cast<std::size_t>(replaced)].pattern = parts[static_cast<std::size_t>(part)].pattern;
                copied.parts.push_back(replaced);
                continue;
            }
            copied.parts.push_back(PartListEditor::copy_as(
                parts, part, base_name(parts[static_cast<std::size_t>(part)].name) + " " + letter(slot)));
        }
        return ConductorEditor::set_variant(conductor, section, slot, copied);
    }

    // how many variants of the whole conductor play part `part` of instrument `instrument`
    static int players(const Conductor& conductor, std::size_t instrument, int part)
    {
        int count = 0;
        for (const Section& s : conductor.sections)
            for (int v = 0; v < s.variant_count(); ++v)
                count += s.part_of(instrument, v) == part ? 1 : 0;
        return count;
    }

    // a new variant of section `section`, a copy of its variant `from`; its slot, or -1 when there is no room
    static int add(Composition& composition, int section, int from)
    {
        return copy(composition, section, from, parts::SECTION_VARIANTS_MAX);
    }
};
} // namespace grms
