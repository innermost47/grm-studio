// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// A roll's commands (app/roll/roll_edits.hpp) on a pattern of four bars of 4/4: a bar copied whole and pasted in the
// bar on screen in place of what it held; hits copied pasted on the same steps of another bar, over it; bars cloned
// right after themselves, then the bars filled selected so that cloning again goes on; clear empties the selection,
// or the whole pattern when nothing is selected; every command undone and redone as one change; what is no longer in
// the pattern forgotten.
#include <vector>

#include "app/roll/roll_edits.hpp"
#include "instruments/handpan/pattern_editor.hpp"
#include "models/handpan/pattern.hpp"
#include "support/test_report.hpp"

using namespace grms;
using handpan::Pattern;
using handpan::PatternEditor;

namespace
{
// the steps of the hits of a bar, in their order
std::vector<int> steps_in(const Pattern& pattern, int bar)
{
    std::vector<int> steps;
    for (const handpan::PatternHit& h : pattern.hits)
        if (h.step / pattern.steps_per_bar() == bar)
            steps.push_back(h.step);
    return steps;
}

Pattern four_bars()
{
    Pattern p = PatternEditor::blank({4, 4}, 4);
    p.hits = {{0, 0}, {4, 1}, {8, 2}, {17, 3}}; // three hits in bar 0, one in bar 1
    return p;
}
} // namespace

int main()
{
    test::TestReport report("roll_edits");

    Pattern p = four_bars();
    ui::RollEdits edits;
    edits.select_bar(p, 0, false);
    report.expect(edits.selection() == std::vector<int>{0, 1, 2} && edits.selected_bars() == std::vector<int>{0},
                  "a bar selected whole: its hits with it");
    edits.copy(p);
    edits.deselect();
    report.expect(edits.paste(p, 1) && steps_in(p, 1) == std::vector<int>{16, 20, 24},
                  "bars copied, pasted in the bar on screen in place of what it held (its hit at step 17 gone)");
    report.expect(edits.selected_bars() == std::vector<int>{1}, "the bar pasted selected");
    edits.undo(p);
    report.expect(p == four_bars() && edits.selection().empty(), "undone as one change, nothing selected");
    edits.redo(p);
    report.expect(steps_in(p, 1) == std::vector<int>{16, 20, 24}, "redone");

    p = four_bars();
    edits.reset();
    edits.select({1});
    edits.copy(p);
    report.expect(edits.paste(p, 2) && steps_in(p, 2) == std::vector<int>{36} && edits.selection() == std::vector<int>{4},
                  "a hit copied pasted on the same step of the bar on screen, the copy selected");

    p = four_bars();
    edits.reset();
    edits.select_bar(p, 0, false);
    int filled = -1;
    report.expect(edits.clone(p, filled) && filled == 1 && steps_in(p, 1) == std::vector<int>{16, 20, 24},
                  "a bar cloned right after itself, in place of what that bar held");
    report.expect(edits.clone(p, filled) && filled == 2 && steps_in(p, 2) == std::vector<int>{32, 36, 40},
                  "cloned again: it goes on filling the pattern");

    p = four_bars();
    edits.reset();
    edits.select({0, 3});
    report.expect(edits.clear(p) && p.hits.size() == 2 && edits.selection().empty(), "clear: the selection removed");
    report.expect(edits.clear(p) && p.hits.empty(), "nothing selected: the whole pattern emptied");
    edits.undo(p);
    edits.undo(p);
    report.expect(p == four_bars(), "both undone in turn");

    edits.select({0, 3});
    p.hits.pop_back();
    edits.keep_within(p);
    report.expect(edits.selection() == std::vector<int>{0}, "a hit no longer in the pattern forgotten");
    edits.select_bar(p, 3, false);
    PatternEditor::set_bars(p, 2);
    edits.keep_within(p);
    report.expect(edits.selected_bars().empty(), "a bar no longer in the pattern forgotten");
    return report.finish();
}
