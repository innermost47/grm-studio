// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// What can be undone and redone (a pattern in a roll; from GRM Hand Pan v0.2.3): the states before each change (a
// whole gesture is one change), the oldest forgotten past a limit. A new change forgets what was undone. How deep it
// is, counted from its first change ever (those forgotten too), to come back to: the changes past a depth dropped.
#pragma once

#include <cstddef>
#include <utility>
#include <vector>

namespace grms
{
template <class State>
class History
{
public:
    explicit History(std::size_t limit) : limit_(limit) {}

    // a change made: `before` is what undo brings back (nothing when nothing changed)
    void record(const State& before, const State& after)
    {
        if (before == after)
            return;
        undo_.push_back(before);
        if (undo_.size() > limit_)
        {
            undo_.erase(undo_.begin());
            ++forgotten_;
        }
        redo_.clear();
    }

    bool can_undo() const { return !undo_.empty(); }
    bool can_redo() const { return !redo_.empty(); }

    // `current` back to what it was before the last change; false when there is none
    bool undo(State& current) { return step(undo_, redo_, current); }
    bool redo(State& current) { return step(redo_, undo_, current); }

    void clear()
    {
        undo_.clear();
        redo_.clear();
    }

    // how many changes can be undone, with those forgotten past the limit
    std::size_t depth() const { return forgotten_ + undo_.size(); }
    // the changes made past `depth` dropped, not undone (what they changed is the caller's to bring back)
    void back_to(std::size_t depth)
    {
        while (!undo_.empty() && this->depth() > depth)
            undo_.pop_back();
    }
    // what can be redone, kept aside and put back
    const std::vector<State>& redos() const { return redo_; }
    void set_redos(std::vector<State> redos) { redo_ = std::move(redos); }

private:
    static bool step(std::vector<State>& from, std::vector<State>& to, State& current)
    {
        if (from.empty())
            return false;
        to.push_back(current);
        current = from.back();
        from.pop_back();
        return true;
    }

    std::size_t limit_;
    std::vector<State> undo_, redo_;
    std::size_t forgotten_ = 0;
};
} // namespace grms
