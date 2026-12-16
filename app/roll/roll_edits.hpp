// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// What a roll's commands do to the pattern it shows (GRM Hand Pan v0.2.3's SequencerView, its commands without its
// drawing): the hits selected, the bars selected as wholes (the gutter of their numbers clicked, Ctrl to add one),
// the clipboard, and the changes that can be undone (a whole gesture is one change, kit/history.hpp). Copy takes bars
// as they lie, rests included, or hits from the start of their bar; paste puts them in the bar on screen (in each bar
// selected, when several are), bars in place of what they held, hits over it, so that a bar is pasted bar after bar
// as the roll scrolls; clone puts them right after themselves, bars selected in turn so that cloning again goes on
// filling the pattern (Anthony, 01/12/2026); clear empties the selection, or the whole pattern when nothing is
// selected. Without JUCE.
#pragma once

#include <algorithm>
#include <cstddef>
#include <functional>
#include <vector>

#include "constants/ui/roll.hpp"
#include "instruments/handpan/pattern_editor.hpp"
#include "kit/history.hpp"
#include "models/handpan/pattern.hpp"

namespace grms::ui
{
class RollEdits
{
public:
    using Pattern = handpan::Pattern;
    using Editor = handpan::PatternEditor;

    const std::vector<int>& selection() const { return selection_; }
    const std::vector<int>& selected_bars() const { return bars_; }
    bool selected(int hit) const { return std::find(selection_.begin(), selection_.end(), hit) != selection_.end(); }
    bool can_undo() const { return history_.can_undo(); }
    bool can_redo() const { return history_.can_redo(); }

    // another pattern shown: nothing selected, nothing to undo
    void reset()
    {
        selection_.clear();
        bars_.clear();
        history_.clear();
    }

    // the pattern changed elsewhere: what no longer is in it forgotten
    void keep_within(const Pattern& pattern)
    {
        const int count = static_cast<int>(pattern.hits.size());
        std::erase_if(selection_, [count](int i) { return i >= count; });
        std::erase_if(bars_, [&](int b) { return b >= pattern.bars; });
    }

    void select(std::vector<int> hits)
    {
        selection_ = std::move(hits);
        bars_.clear();
    }

    void select_only(int hit) { select({hit}); }

    // a hit in or out of the selection
    void toggle(int hit)
    {
        bars_.clear();
        if (const auto found = std::find(selection_.begin(), selection_.end(), hit); found != selection_.end())
            selection_.erase(found);
        else
            selection_.push_back(hit);
    }

    // a hit added to the selection, if it was not in it
    void include(int hit)
    {
        if (!selected(hit))
            selection_.push_back(hit);
    }

    void deselect()
    {
        selection_.clear();
        bars_.clear();
    }

    // a bar selected whole, its hits with it; `add`: in or out among the bars already selected
    void select_bar(const Pattern& pattern, int bar, bool add)
    {
        if (bar < 0 || bar >= pattern.bars)
            return;
        const auto found = std::find(bars_.begin(), bars_.end(), bar);
        if (!add)
            bars_ = {bar};
        else if (found != bars_.end())
            bars_.erase(found);
        else
            bars_.push_back(bar);
        selection_ = Editor::in_bars(pattern, bars_);
    }

    void select_all(const Pattern& pattern) { select(Editor::all(pattern)); }

    void copy(const Pattern& pattern)
    {
        bars_clipboard_ = !bars_.empty();
        if (bars_clipboard_)
            clipboard_ = Editor::copy_bars(pattern, bars_);
        else if (!selection_.empty())
            clipboard_ = Editor::copy_in_bar(pattern, selection_); // their place in their bar kept
    }

    bool cut(Pattern& pattern)
    {
        copy(pattern);
        return remove_selection(pattern);
    }

    // into `shown_bar` (into each bar selected, when several are)
    bool paste(Pattern& pattern, int shown_bar)
    {
        const std::vector<int> into = bars_.size() > 1 ? bars_ : std::vector<int>{shown_bar};
        const bool whole_bars = bars_clipboard_;
        std::vector<int> added;
        const bool changed = commit(pattern, [&](Pattern& p) {
            added = whole_bars ? Editor::paste_bars(p, clipboard_, into) : Editor::paste_into_bars(p, clipboard_, into);
        });
        if (whole_bars)
        {
            bars_ = into;
            selection_ = Editor::in_bars(pattern, into);
        }
        else
            select(added);
        return changed;
    }

    // the selection again right after itself; `first_filled` the first bar the bars cloned now fill (-1: none), for
    // the roll to go there
    bool clone(Pattern& pattern, int& first_filled)
    {
        std::vector<int> added, filled;
        const std::vector<int> from = selection_, bars = bars_;
        const bool changed = commit(pattern, [&](Pattern& p) {
            added = bars.empty() ? Editor::clone(p, from) : Editor::clone_bars(p, bars, filled);
        });
        first_filled = filled.empty() ? -1 : *std::min_element(filled.begin(), filled.end());
        if (!filled.empty())
        {
            bars_ = filled;
            selection_ = Editor::in_bars(pattern, filled);
        }
        else if (!added.empty())
            select(added);
        return changed;
    }

    // the selection removed, or the whole pattern emptied when nothing is selected (an empty bar selected is emptied,
    // not the pattern)
    bool clear(Pattern& pattern)
    {
        if (selection_.empty() && bars_.empty())
            return commit(pattern, [](Pattern& p) { Editor::clear(p); });
        return remove_selection(pattern);
    }

    bool remove_selection(Pattern& pattern)
    {
        const std::vector<int> gone = selection_;
        deselect();
        return commit(pattern, [&](Pattern& p) { Editor::remove(p, gone); });
    }

    // a change of its own, undoable as one; whether the pattern changed
    bool commit(Pattern& pattern, const std::function<void(Pattern&)>& change)
    {
        const Pattern before = pattern;
        change(pattern);
        history_.record(before, pattern);
        return pattern != before;
    }

    // a gesture ended (a drag, from the pattern it began on): one change
    void record(const Pattern& before, const Pattern& after) { history_.record(before, after); }

    bool undo(Pattern& pattern)
    {
        if (!history_.undo(pattern))
            return false;
        deselect();
        return true;
    }

    bool redo(Pattern& pattern)
    {
        if (!history_.redo(pattern))
            return false;
        deselect();
        return true;
    }

private:
    std::vector<int> selection_; // the selected hits' indices
    std::vector<int> bars_;      // the bars selected as wholes (their hits in the selection), in the order chosen
    std::vector<handpan::PatternHit> clipboard_;
    bool bars_clipboard_ = false; // the clipboard holds whole bars (pasted in place of what a bar holds)
    History<Pattern> history_{roll::HISTORY_LIMIT};
};
} // namespace grms::ui
