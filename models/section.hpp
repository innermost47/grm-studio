// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once

#include <algorithm>
#include <cstddef>
#include <string>
#include <vector>

#include "constants/parts.hpp"
#include "models/section_variant.hpp"
#include "models/time_signature.hpp"

namespace grms
{
// a section of the piece, a card of the conductor (docs/architecture.md section 5): its variants (A, then up to
// parts::SECTION_VARIANTS_MAX, Anthony 16/12/2026), each saying which part each instrument plays (by the session's
// order; NO_PART or none given: it rests), so many bars of its signature, played so many times, each time the variant
// its order says (A A A B: a fill at the end). A part shorter than the section loops in it, a longer one is cut at
// its end.
struct Section
{
    static constexpr int NO_PART = -1;

    std::string name;
    std::vector<SectionVariant> variants{SectionVariant{}};
    std::vector<int> order; // the variant each repeat plays; a repeat past its end, or naming none, plays A
    int bars = 1;
    TimeSignature signature;
    int repeats = 1;
    bool folded = false; // its card folded to its narrow view: how it is shown, not what it plays

    int variant_count() const { return std::max(1, static_cast<int>(variants.size())); }

    // the part instrument `instrument` plays in variant `variant`, or NO_PART
    int part_of(std::size_t instrument, int variant = 0) const
    {
        if (variant < 0 || variant >= static_cast<int>(variants.size()))
            return NO_PART;
        const std::vector<int>& parts = variants[static_cast<std::size_t>(variant)].parts;
        return instrument < parts.size() ? parts[instrument] : NO_PART;
    }

    // the variant repeat `repeat` plays
    int variant_at(int repeat) const
    {
        if (repeat < 0 || repeat >= static_cast<int>(order.size()))
            return 0;
        const int variant = order[static_cast<std::size_t>(repeat)];
        return variant >= 0 && variant < static_cast<int>(variants.size()) ? variant : 0;
    }

    // whether any variant plays part `part` of instrument `instrument`
    bool plays(std::size_t instrument, int part) const
    {
        for (int v = 0; v < static_cast<int>(variants.size()); ++v)
            if (part_of(instrument, v) == part)
                return true;
        return false;
    }

    // one bar, in quarter notes
    double bar_beats() const { return parts::QUARTER_NOTE * signature.numerator / signature.denominator; }

    // the section played once, and all its repeats, in quarter notes
    double once_beats() const { return bar_beats() * std::max(1, bars); }
    double length_beats() const { return once_beats() * std::max(1, repeats); }

    bool operator==(const Section&) const = default;
};
} // namespace grms
