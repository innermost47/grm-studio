// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// The changes to what is composed that can be undone (Anthony, 16/12/2026: one undo for the whole studio): cards,
// variants, parts and the hits of the roll alike, each change of the composition (models/composition.hpp) one step,
// a gesture (a hit dragged) one step however many changes it makes. Which cards are selected, whether the selection
// loops and which cards are folded are not changes: they make no step, and stay as they are when a step is undone or
// redone. A draft (what a dialog builds, the room's: ticket 36) is undone step by step while it lasts, never further
// than where it began; kept, it is one step; dropped, it leaves no trace (what could be redone before it put back).
#pragma once

#include <algorithm>
#include <cstddef>
#include <optional>
#include <utility>
#include <vector>

#include "constants/parts.hpp"
#include "kit/history.hpp"
#include "models/composition.hpp"

namespace grms
{
class CompositionHistory
{
public:
    explicit CompositionHistory(std::size_t limit = parts::EDIT_HISTORY_LIMIT) : history_(limit) {}

    // a change made, from `before` to `after` (within a gesture: the gesture's)
    void changed(const Composition& before, const Composition& after)
    {
        if (!gesture_)
            record(before, after);
    }

    // a gesture begins on `now` (one already begun goes on), and ends on `now`: one step
    void begin_gesture(const Composition& now)
    {
        if (!gesture_)
            gesture_ = now;
    }
    void end_gesture(const Composition& now)
    {
        if (!gesture_)
            return;
        const Composition before = std::move(*gesture_);
        gesture_.reset();
        record(before, now);
    }
    bool in_gesture() const { return gesture_.has_value(); }

    // a draft begins on `now` (a gesture going on ended first; one already begun goes on)
    void begin_draft(const Composition& now)
    {
        end_gesture(now);
        if (draft_)
            return;
        draft_ = now;
        draft_depth_ = history_.depth();
        draft_redos_ = history_.redos();
    }
    // the draft kept as one step, from where it began to `now`
    void keep_draft(const Composition& now)
    {
        end_gesture(now);
        if (!draft_)
            return;
        history_.back_to(draft_depth_);
        const Composition before = std::move(*draft_);
        draft_.reset();
        record(before, now);
    }
    // the draft dropped: `current` as it was where it began, the history as it was then
    bool drop_draft(Composition& current)
    {
        if (!draft_)
            return false;
        gesture_.reset();
        history_.back_to(draft_depth_);
        history_.set_redos(std::move(draft_redos_));
        current = std::move(*draft_);
        draft_.reset();
        return true;
    }
    bool in_draft() const { return draft_.has_value(); }

    bool can_undo() const { return history_.can_undo() && !(draft_ && history_.depth() <= draft_depth_); }
    bool can_redo() const { return history_.can_redo(); }

    // `current` as it was before the last step, or after the step last undone (a gesture going on ended first); its
    // selection and its loop kept
    bool undo(Composition& current) { return step(current, &History<Composition>::undo); }
    bool redo(Composition& current) { return step(current, &History<Composition>::redo); }

private:
    // what is composed, without what is only chosen
    static Composition content(Composition c)
    {
        c.conductor.loop = false;
        c.conductor.selected_first = c.conductor.selected_last = -1;
        for (Section& section : c.conductor.sections)
            section.folded = false;
        for (PlacedInstrument& instrument : c.instruments)
            instrument.others.clear();
        return c;
    }

    void record(const Composition& before, const Composition& after)
    {
        if (content(before) != content(after))
            history_.record(before, after);
    }

    bool step(Composition& current, bool (History<Composition>::*move)(Composition&))
    {
        end_gesture(current);
        if (move == &History<Composition>::undo && !can_undo()) // a draft is not undone past where it began
            return false;
        const Conductor chosen = current.conductor;
        const std::vector<PlacedInstrument> shown = current.instruments;
        if (!(history_.*move)(current))
            return false;
        Conductor& c = current.conductor;
        const int last = static_cast<int>(c.sections.size()) - 1;
        c.loop = chosen.loop;
        c.selected_first = chosen.selected_first <= last ? chosen.selected_first : -1;
        c.selected_last = chosen.selected_first <= last ? std::min(chosen.selected_last, last) : -1;
        for (std::size_t s = 0; s < c.sections.size(); ++s) // a card folded stays so, by its place in the row
            c.sections[s].folded = s < chosen.sections.size() && chosen.sections[s].folded;
        if (current.instruments.size() == shown.size()) // what each roll shows of the others stays so
            for (std::size_t i = 0; i < shown.size(); ++i)
                current.instruments[i].others = shown[i].others;
        return true;
    }

    History<Composition> history_;
    std::optional<Composition> gesture_;
    std::optional<Composition> draft_;
    std::size_t draft_depth_ = 0;
    std::vector<Composition> draft_redos_;
};
} // namespace grms
