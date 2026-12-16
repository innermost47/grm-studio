// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// What can be undone and redone (kit/history.hpp): each change undone in turn, then redone; a change that changes
// nothing not kept; a new change forgets what was undone; the oldest forgotten past the limit.
#include "kit/history.hpp"
#include "support/test_report.hpp"

int main()
{
    grms::test::TestReport report("history");
    grms::History<int> history(3);
    int state = 0;
    for (int next = 1; next <= 2; ++next)
    {
        history.record(state, next);
        state = next;
    }
    history.record(state, state);
    report.expect(history.undo(state) && state == 1 && history.undo(state) && state == 0 && !history.undo(state),
                  "each change undone in turn; nothing kept that changed nothing");
    report.expect(history.redo(state) && state == 1 && history.can_redo(), "redone");
    history.record(state, 7);
    state = 7;
    report.expect(!history.can_redo(), "a new change forgets what was undone");

    grms::History<int> short_memory(2);
    int s = 0;
    for (int next = 1; next <= 4; ++next)
    {
        short_memory.record(s, next);
        s = next;
    }
    report.expect(short_memory.undo(s) && short_memory.undo(s) && s == 2 && !short_memory.undo(s),
                  "the oldest forgotten past the limit");
    return report.finish();
}
