// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// The changes the hand pan roll makes to a pattern (GRM Hand Pan v0.2.3's PatternEditor). A player has two hands, a
// finger each: a step never takes more than two (a second hit on the same field is a flam; a harmonic takes both).
// Hits are added at the end of the list, so that the indices of the others (a selection) still hold; a gesture (a
// drag) is computed from the pattern as it was when it began, never from its own last step, so that nothing drifts.
// A blank pattern takes the steps per beat its signature is offered with (constants/parts.hpp).
#pragma once

#include <algorithm>
#include <cstddef>
#include <functional>
#include <vector>

#include "constants/parts.hpp"
#include "models/handpan/pattern.hpp"

namespace grms::handpan
{
class PatternEditor
{
public:
    // two hands: no more at one step
    static constexpr int MAX_HANDS_PER_STEP = 2;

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

    // the hands a hit takes: a harmonic both (one laid, the other striking)
    static int hands_of(HitKind kind) { return kind == HitKind::harmonic_fifth || kind == HitKind::harmonic_octave ? 2 : 1; }

    static int hits_at(const Pattern& pattern, int step)
    {
        return static_cast<int>(
            std::count_if(pattern.hits.begin(), pattern.hits.end(), [step](const PatternHit& h) { return h.step == step; }));
    }

    // the hands the hits of a step take
    static int hands_at(const Pattern& pattern, int step)
    {
        int hands = 0;
        for (const PatternHit& h : pattern.hits)
            hands += h.step == step ? hands_of(h.kind) : 0;
        return hands;
    }

    // every hit within the pattern and every step taking two hands at most
    static bool playable(const Pattern& pattern)
    {
        std::vector<int> count(static_cast<std::size_t>(std::max(0, pattern.step_count())), 0);
        for (const PatternHit& h : pattern.hits)
        {
            if (h.step < 0 || h.step >= pattern.step_count())
                return false;
            if ((count[static_cast<std::size_t>(h.step)] += hands_of(h.kind)) > MAX_HANDS_PER_STEP)
                return false;
        }
        return true;
    }

    static std::vector<int> all(const Pattern& pattern)
    {
        std::vector<int> indices(pattern.hits.size());
        for (std::size_t i = 0; i < indices.size(); ++i)
            indices[i] = static_cast<int>(i);
        return indices;
    }

    // the hit's index, or -1 when it does not fit (past the pattern, or more hands than two at its step)
    static int add(Pattern& pattern, const PatternHit& hit)
    {
        if (hit.step < 0 || hit.step >= pattern.step_count() ||
            hands_at(pattern, hit.step) + hands_of(hit.kind) > MAX_HANDS_PER_STEP)
            return -1;
        pattern.hits.push_back(hit);
        return static_cast<int>(pattern.hits.size()) - 1;
    }

    // the hit on `field` at `step` (the last drawn, if a flam), or -1
    static int find(const Pattern& pattern, int step, int field)
    {
        for (std::size_t i = pattern.hits.size(); i-- > 0;)
            if (pattern.hits[i].step == step && pattern.hits[i].field == field)
                return static_cast<int>(i);
        return -1;
    }

    static void remove(Pattern& pattern, std::vector<int> indices)
    {
        std::sort(indices.begin(), indices.end(), std::greater<int>());
        indices.erase(std::unique(indices.begin(), indices.end()), indices.end());
        for (const int i : indices)
            if (valid(pattern, i))
                pattern.hits.erase(pattern.hits.begin() + i);
    }

    // the selection `delta` louder (or softer), from the pattern as the gesture began
    static void resize(Pattern& pattern, const Pattern& base, const std::vector<int>& indices, double delta)
    {
        pattern = base;
        for (const int i : indices)
            if (valid(base, i))
                pattern.hits[static_cast<std::size_t>(i)].size =
                    std::clamp(base.hits[static_cast<std::size_t>(i)].size + delta, 0.0, 1.0);
    }

    // the selection moved, from the pattern as the gesture began: `steps` later (or earlier), (dx, dy) further on
    // their fields (in their room), and onto `field` when it is one hit (-1: the fields stay); false, and the pattern
    // as it began, when a hit would leave the pattern or a step would take more than two hands
    static bool move(Pattern& pattern, const Pattern& base, const std::vector<int>& indices, int steps, int field,
                     double dx, double dy)
    {
        Pattern moved = base;
        for (const int i : indices)
        {
            if (!valid(base, i))
                continue;
            PatternHit& h = moved.hits[static_cast<std::size_t>(i)];
            h.step += steps;
            if (field >= 0 && indices.size() == 1)
                h.field = field;
            h.x = std::clamp(h.x + dx, -1.0, 1.0);
            h.y = std::clamp(h.y + dy, -1.0, 1.0);
        }
        const bool fits = playable(moved);
        pattern = fits ? moved : base;
        return fits;
    }

    static void set_hand(Pattern& pattern, const std::vector<int>& indices, HandChoice hand)
    {
        for (const int i : indices)
            if (valid(pattern, i))
                pattern.hits[static_cast<std::size_t>(i)].hand = hand;
    }

    // a strike, a muted strike, or a harmonic; a hit left as it was when its step has no hand free for it
    static void set_kind(Pattern& pattern, const std::vector<int>& indices, HitKind kind)
    {
        for (const int i : indices)
            if (valid(pattern, i))
            {
                PatternHit& hit = pattern.hits[static_cast<std::size_t>(i)];
                const HitKind was = hit.kind;
                hit.kind = kind;
                if (!playable(pattern))
                    hit.kind = was;
            }
    }

    // how long a muted note's or a harmonic's finger stays laid (a step at least), and how hard it presses (0..1)
    static void set_length(Pattern& pattern, const std::vector<int>& indices, int length)
    {
        for (const int i : indices)
            if (valid(pattern, i))
                pattern.hits[static_cast<std::size_t>(i)].length = std::max(1, length);
    }

    static void set_press(Pattern& pattern, const std::vector<int>& indices, double press)
    {
        for (const int i : indices)
            if (valid(pattern, i))
                pattern.hits[static_cast<std::size_t>(i)].press = std::clamp(press, 0.0, 1.0);
    }

    // the selected hits, their steps from `origin` (a clipboard: a bar's, from its first step, keeps its rests)
    static std::vector<PatternHit> copy(const Pattern& pattern, const std::vector<int>& indices, int origin)
    {
        std::vector<PatternHit> clip;
        for (const int i : indices)
            if (valid(pattern, i))
            {
                clip.push_back(pattern.hits[static_cast<std::size_t>(i)]);
                clip.back().step -= origin;
            }
        return clip;
    }

    // the selected hits, their steps from the earliest one
    static std::vector<PatternHit> copy(const Pattern& pattern, const std::vector<int>& indices)
    {
        return copy(pattern, indices, first_step(pattern, indices));
    }

    // the selected hits, their steps from the start of the bar of the earliest (pasted into another bar, they fall on
    // the same steps of it)
    static std::vector<PatternHit> copy_in_bar(const Pattern& pattern, const std::vector<int>& indices)
    {
        const int per_bar = pattern.steps_per_bar();
        return copy(pattern, indices, first_step(pattern, indices) / per_bar * per_bar);
    }

    // the hits of these bars
    static std::vector<int> in_bars(const Pattern& pattern, const std::vector<int>& bars)
    {
        const int per_bar = pattern.steps_per_bar();
        std::vector<int> indices;
        for (std::size_t i = 0; i < pattern.hits.size(); ++i)
            if (std::find(bars.begin(), bars.end(), pattern.hits[i].step / per_bar) != bars.end())
                indices.push_back(static_cast<int>(i));
        return indices;
    }

    // these bars' hits, their steps from the first of them (a clipboard)
    static std::vector<PatternHit> copy_bars(const Pattern& pattern, const std::vector<int>& bars)
    {
        if (bars.empty())
            return {};
        return copy(pattern, in_bars(pattern, bars),
                    *std::min_element(bars.begin(), bars.end()) * pattern.steps_per_bar());
    }

    static void clear_bars(Pattern& pattern, const std::vector<int>& bars) { remove(pattern, in_bars(pattern, bars)); }

    // a clipboard put from `step` on; the indices of the hits that fit (the others are left out)
    static std::vector<int> paste(Pattern& pattern, const std::vector<PatternHit>& clip, int step)
    {
        std::vector<int> added;
        for (PatternHit h : clip)
        {
            h.step += step;
            const int index = add(pattern, h);
            if (index >= 0)
                added.push_back(index);
        }
        return added;
    }

    // a clipboard put from the first step of each of these bars, over what they hold; the indices of the hits that fit
    static std::vector<int> paste_into_bars(Pattern& pattern, const std::vector<PatternHit>& clip,
                                            const std::vector<int>& bars)
    {
        std::vector<int> added;
        for (const int bar : bars)
            if (bar >= 0 && bar < pattern.bars)
            {
                const std::vector<int> put = paste(pattern, clip, bar * pattern.steps_per_bar());
                added.insert(added.end(), put.begin(), put.end());
            }
        return added;
    }

    // a clipboard put from the first step of each of these bars, in place of what they held
    static std::vector<int> paste_bars(Pattern& pattern, const std::vector<PatternHit>& clip, const std::vector<int>& bars)
    {
        clear_bars(pattern, bars);
        return paste_into_bars(pattern, clip, bars);
    }

    // these bars again, as they lie, right after the last of them, in place of what those held; `filled` the bars
    // they now hold (within the pattern); the indices of the hits that fit
    static std::vector<int> clone_bars(Pattern& pattern, const std::vector<int>& bars, std::vector<int>& filled)
    {
        filled.clear();
        if (bars.empty())
            return {};
        const auto [first, last] = std::minmax_element(bars.begin(), bars.end());
        const int span = *last - *first + 1, after = *last + 1;
        for (const int bar : bars)
            if (bar + span < pattern.bars)
                filled.push_back(bar + span);
        const std::vector<PatternHit> clip = copy_bars(pattern, bars);
        clear_bars(pattern, filled);
        return paste(pattern, clip, after * pattern.steps_per_bar());
    }

    // the selection again, right after itself; the indices of the copies that fit
    static std::vector<int> clone(Pattern& pattern, const std::vector<int>& indices)
    {
        int last = -1;
        for (const int i : indices)
            if (valid(pattern, i))
                last = std::max(last, pattern.hits[static_cast<std::size_t>(i)].step);
        if (last < 0)
            return {};
        return paste(pattern, copy(pattern, indices), last + 1);
    }

    static void clear(Pattern& pattern) { pattern.hits.clear(); }

    // so many bars (within their bounds), the hits past the new end dropped
    static void set_bars(Pattern& pattern, int bars)
    {
        pattern.bars = std::clamp(bars, 1, parts::SECTION_BARS_MAX);
        const int end = pattern.step_count();
        std::erase_if(pattern.hits, [end](const PatternHit& h) { return h.step >= end; });
    }

    // in another signature (its steps a beat those it is offered with), the hits past the new end dropped
    static void set_signature(Pattern& pattern, TimeSignature signature)
    {
        pattern.signature = signature;
        pattern.steps_per_beat = steps_per_beat(signature);
        set_bars(pattern, pattern.bars);
    }

private:
    static bool valid(const Pattern& pattern, int i) { return i >= 0 && i < static_cast<int>(pattern.hits.size()); }

    static int first_step(const Pattern& pattern, const std::vector<int>& indices)
    {
        int first = pattern.step_count();
        for (const int i : indices)
            if (valid(pattern, i))
                first = std::min(first, pattern.hits[static_cast<std::size_t>(i)].step);
        return first;
    }
};
} // namespace grms::handpan
