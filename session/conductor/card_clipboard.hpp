// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// The cards selected, copied, cut, pasted, duplicated, cloned and removed (Anthony, 16/12/2026: the usual edits between
// the cards, with their shortcuts). What is acted on is the selection (models/conductor.hpp: from selected_first to
// selected_last); what is pasted, duplicated or cloned goes right after it (at the end when nothing is selected) and
// becomes the selection. A duplicate plays the same parts as its card (a change to one is heard in both); a clone
// plays copies of them, its own ("Groove 2"), each part copied once however many of its variants play it. A card
// pasted where a part it played no longer is rests there.
#pragma once

#include <cstddef>
#include <iterator>
#include <map>
#include <utility>
#include <vector>

#include "models/composition.hpp"
#include "models/conductor.hpp"
#include "models/section.hpp"
#include "session/conductor/conductor_editor.hpp"
#include "session/parts/part_list_editor.hpp"

namespace grms
{
class CardClipboard
{
public:
    bool empty() const { return copied_.empty(); }

    // the cards selected kept; whether there were any
    bool copy(const Conductor& conductor)
    {
        if (!selected(conductor))
            return false;
        copied_.assign(conductor.sections.begin() + conductor.selected_first,
                       conductor.sections.begin() + conductor.selected_last + 1);
        return true;
    }

    bool cut(Conductor& conductor) { return copy(conductor) && remove(conductor); }

    // the cards kept, after the selection; whether there were any
    bool paste(Composition& composition) const
    {
        if (copied_.empty())
            return false;
        std::vector<Section> pasted = copied_;
        for (Section& section : pasted)
            for (SectionVariant& variant : section.variants)
                for (std::size_t i = 0; i < variant.parts.size(); ++i)
                    if (i >= composition.parts.size() ||
                        variant.parts[i] >= static_cast<int>(composition.parts[i].size()))
                        variant.parts[i] = Section::NO_PART;
        insert(composition.conductor, std::move(pasted));
        return true;
    }

    // the cards selected again right after them, playing the same parts
    static bool duplicate(Conductor& conductor)
    {
        if (!selected(conductor))
            return false;
        insert(conductor, {conductor.sections.begin() + conductor.selected_first,
                           conductor.sections.begin() + conductor.selected_last + 1});
        return true;
    }

    // the cards selected again right after them, each playing its own copies of their parts
    static bool clone(Composition& composition)
    {
        Conductor& conductor = composition.conductor;
        if (!selected(conductor))
            return false;
        std::vector<Section> clones(conductor.sections.begin() + conductor.selected_first,
                                    conductor.sections.begin() + conductor.selected_last + 1);
        std::vector<std::map<int, int>> copied(composition.parts.size()); // a part's copy, by instrument
        for (Section& section : clones)
            for (SectionVariant& variant : section.variants)
                for (std::size_t i = 0; i < variant.parts.size() && i < composition.parts.size(); ++i)
                {
                    int& part = variant.parts[i];
                    if (part == Section::NO_PART)
                        continue;
                    auto found = copied[i].find(part);
                    if (found == copied[i].end())
                    {
                        std::vector<handpan::HandPanPart>& parts = composition.parts[i];
                        const int copy = part < static_cast<int>(parts.size())
                                             ? PartListEditor::copy_as(parts, part,
                                                                       parts[static_cast<std::size_t>(part)].name)
                                             : Section::NO_PART;
                        found = copied[i].emplace(part, copy).first;
                    }
                    part = found->second;
                }
        insert(conductor, std::move(clones));
        return true;
    }

    // the cards selected removed
    static bool remove(Conductor& conductor)
    {
        if (!selected(conductor))
            return false;
        conductor.sections.erase(conductor.sections.begin() + conductor.selected_first,
                                 conductor.sections.begin() + conductor.selected_last + 1);
        ConductorEditor::select(conductor, -1, -1);
        return true;
    }

private:
    static bool selected(const Conductor& conductor)
    {
        const int size = static_cast<int>(conductor.sections.size());
        return conductor.selected_first >= 0 && conductor.selected_first <= conductor.selected_last &&
               conductor.selected_last < size;
    }

    // `sections` after the selection (at the end without one), selected
    static void insert(Conductor& conductor, std::vector<Section> sections)
    {
        const int at = selected(conductor) ? conductor.selected_last + 1 : static_cast<int>(conductor.sections.size());
        const int count = static_cast<int>(sections.size());
        conductor.sections.insert(conductor.sections.begin() + at, std::make_move_iterator(sections.begin()),
                                  std::make_move_iterator(sections.end()));
        ConductorEditor::select(conductor, at, at + count - 1);
    }

    std::vector<Section> copied_;
};
} // namespace grms
