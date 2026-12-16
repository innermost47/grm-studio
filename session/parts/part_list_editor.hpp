// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// What the roll and the cards change to an instrument's list of parts (models/handpan/hand_pan_part.hpp): a new part
// (blank, in a signature), a part duplicated right after itself, renamed, removed. The conductor's sections name parts
// by their place in the list: a part removed, the sections that played it rest and those playing a later one follow
// it (session/conductor/conductor_editor.hpp); a part duplicated is put at the end, so that no section changes.
#pragma once

#include <cstddef>
#include <string>
#include <vector>

#include "instruments/handpan/pattern_editor.hpp"
#include "models/conductor.hpp"
#include "models/handpan/hand_pan_part.hpp"
#include "models/time_signature.hpp"
#include "session/conductor/conductor_editor.hpp"

namespace grms
{
class PartListEditor
{
public:
    using Parts = std::vector<handpan::HandPanPart>;

    // the name a new part takes: "Part N", N the first not taken
    static std::string next_name(const Parts& parts)
    {
        for (std::size_t n = parts.size() + 1;; ++n)
        {
            const std::string name = "Part " + std::to_string(n);
            if (!taken(parts, name))
                return name;
        }
    }

    // a blank part of one bar of `signature` at the end; its index
    static int add(Parts& parts, TimeSignature signature)
    {
        parts.push_back({next_name(parts), handpan::PatternEditor::blank(signature, 1)});
        return static_cast<int>(parts.size()) - 1;
    }

    // part `index` again at the end, named after it ("Groove copy"); its index, or -1
    static int duplicate(Parts& parts, int index)
    {
        return valid(parts, index) ? copy_as(parts, index, parts[static_cast<std::size_t>(index)].name + " copy") : -1;
    }

    // part `index` again at the end, named `name` ("Groove B"; "Groove B 2" when taken); its index, or -1
    static int copy_as(Parts& parts, int index, const std::string& name)
    {
        if (!valid(parts, index))
            return -1;
        handpan::HandPanPart copy = parts[static_cast<std::size_t>(index)];
        copy.name = name;
        for (int n = 2; taken(parts, copy.name); ++n)
            copy.name = name + " " + std::to_string(n);
        parts.push_back(copy);
        return static_cast<int>(parts.size()) - 1;
    }

    static void rename(Parts& parts, int index, const std::string& name)
    {
        if (valid(parts, index) && !name.empty())
            parts[static_cast<std::size_t>(index)].name = name;
    }

    // part `index` of `instrument` removed, the conductor's sections following
    static void remove(Parts& parts, Conductor& conductor, std::size_t instrument, int index)
    {
        if (!valid(parts, index))
            return;
        parts.erase(parts.begin() + index);
        ConductorEditor::forget_part(conductor, instrument, index);
    }

private:
    static bool valid(const Parts& parts, int index) { return index >= 0 && index < static_cast<int>(parts.size()); }

    static bool taken(const Parts& parts, const std::string& name)
    {
        for (const handpan::HandPanPart& p : parts)
            if (p.name == name)
                return true;
        return false;
    }
};
} // namespace grms
