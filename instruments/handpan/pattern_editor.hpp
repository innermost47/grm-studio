// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// The changes the Hand Pan Roll makes to a pattern (GRM Hand Pan's PatternEditor): a blank one in a signature (its
// steps per beat those the signature is offered with, constants/parts.hpp), a hit put on a step and a field (two at
// most there: two hands), found under a step and a field, changed, removed; bars added or taken away (the hits past
// the end dropped).
#pragma once

#include <algorithm>
#include <cstddef>
#include <iterator>
#include <optional>

#include "constants/parts.hpp"
#include "models/handpan/pattern.hpp"

namespace grms::handpan
{
class PatternEditor
{
public:
    // two hands: no more hits at one step
    static constexpr int MAX_HITS_PER_STEP = 2;

    // a pattern of `bars` bars of `signature`, nothing drawn
    static Pattern blank(TimeSignature signature, int bars)
    {
        Pattern pattern;
        pattern.signature = signature;
        pattern.steps_per_beat = steps_per_beat(signature);
        pattern.bars = std::clamp(bars, 1, parts::SECTION_BARS_MAX);
        return pattern;
    }

    // the steps in a beat a signature is offered with (sixteenths), the default for one not offered
    static int steps_per_beat(TimeSignature signature)
    {
        for (const auto& offered : parts::SIGNATURES)
            if (offered[0] == signature.numerator && offered[1] == signature.denominator)
                return offered[2];
        return parts::STEPS_PER_BEAT_DEFAULT;
    }

    // `hit` added (its index), unless its step is past the end or already holds two hits
    static std::optional<std::size_t> add(Pattern& pattern, const PatternHit& hit)
    {
        if (hit.step < 0 || hit.step >= pattern.step_count() || hits_at(pattern, hit.step) >= MAX_HITS_PER_STEP)
            return std::nullopt;
        pattern.hits.push_back(hit);
        return pattern.hits.size() - 1;
    }

    // the hit on `field` at `step` (the last drawn, if a flam), if any
    static std::optional<std::size_t> find(const Pattern& pattern, int step, int field)
    {
        for (std::size_t i = pattern.hits.size(); i-- > 0;)
            if (pattern.hits[i].step == step && pattern.hits[i].field == field)
                return i;
        return std::nullopt;
    }

    static void remove(Pattern& pattern, std::size_t index)
    {
        if (index < pattern.hits.size())
            pattern.hits.erase(pattern.hits.begin() + static_cast<std::ptrdiff_t>(index));
    }

    // so many bars, the hits past the new end dropped
    static void set_bars(Pattern& pattern, int bars)
    {
        pattern.bars = std::clamp(bars, 1, parts::SECTION_BARS_MAX);
        const int end = pattern.step_count();
        std::erase_if(pattern.hits, [&](const PatternHit& h) { return h.step >= end; });
    }

    static int hits_at(const Pattern& pattern, int step)
    {
        return static_cast<int>(
            std::count_if(pattern.hits.begin(), pattern.hits.end(), [&](const PatternHit& h) { return h.step == step; }));
    }
};
} // namespace grms::handpan
