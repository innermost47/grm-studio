// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once

#include <algorithm>
#include <cstddef>
#include <string>
#include <vector>

#include "constants/parts.hpp"
#include "models/time_signature.hpp"

namespace grms
{
// a section of the piece, a card of the conductor (docs/architecture.md section 5): which part each instrument plays
// (by the session's order; NO_PART or none given: it rests), so many bars of its signature, played so many times.
// A part shorter than the section loops in it, a longer one is cut at its end.
struct Section
{
    static constexpr int NO_PART = -1;

    std::string name;
    std::vector<int> parts; // each instrument's, an index in its parts
    int bars = 1;
    TimeSignature signature;
    int repeats = 1;

    // the part instrument `instrument` plays, or NO_PART
    int part_of(std::size_t instrument) const { return instrument < parts.size() ? parts[instrument] : NO_PART; }

    // one bar, in quarter notes
    double bar_beats() const { return parts::QUARTER_NOTE * signature.numerator / signature.denominator; }

    // the section played once, and all its repeats, in quarter notes
    double once_beats() const { return bar_beats() * std::max(1, bars); }
    double length_beats() const { return once_beats() * std::max(1, repeats); }

    bool operator==(const Section&) const = default;
};
} // namespace grms
