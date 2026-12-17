// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// One undo for the whole studio (session/composition_history.hpp; Anthony, 16/12/2026): a card added, a part's hit
// drawn, a variant made, each one step, undone and redone in order; a gesture (a hit dragged through many places) one
// step; choosing cards, looping them, folding one or ticking a roll's ghost no step, and kept as they are when a step
// is undone (a selection past the cards there are then let go); a new change forgets what was undone. A draft (the
// room built in its dialog): undone step by step, never past where it began; kept, one step; dropped, no trace, what
// could be redone before it put back.
#include <vector>

#include "instruments/handpan/pattern_editor.hpp"
#include "models/composition.hpp"
#include "models/ghost_choice.hpp"
#include "models/placed_instrument.hpp"
#include "models/section.hpp"
#include "session/composition_history.hpp"
#include "support/hand_pan_bodies.hpp"
#include "support/test_report.hpp"

using namespace grms;

int main()
{
    test::TestReport report("composition_history");

    Composition start;
    Section verse;
    verse.name = "A";
    verse.variants = {{{0}}};
    start.conductor.sections = {verse};
    start.instruments = {test::playing({{"Groove", handpan::PatternEditor::blank({4, 4}, 1)}})};
    const auto parts = [](const Composition& c) { return test::pan(c.instruments[0]).parts; };

    CompositionHistory history;
    Composition now = start;
    const auto change = [&](auto&& edit) {
        const Composition before = now;
        edit(now);
        history.changed(before, now);
    };

    change([](Composition& c) { test::pan(c.instruments[0]).parts[0].pattern.hits.push_back({0, 0}); }); // a hit drawn
    change([&](Composition& c) { c.conductor.sections.push_back(verse); });                              // a card added
    change([](Composition& c) { c.conductor.sections[1].variants.push_back({{0}}); });                   // a variant
    Composition three = now;
    three.conductor.sections[0].folded = true; // the fold made below stays through undo and redo
    three.instruments[0].others = {GhostChoice::nearby}; // and the ghost ticked
    change([](Composition& c) { c.conductor.selected_first = c.conductor.selected_last = 1; }); // chosen
    change([](Composition& c) { c.conductor.loop = true; });                                     // looped
    change([](Composition& c) { c.conductor.sections[0].folded = true; });                       // folded
    change([](Composition& c) { c.instruments[0].others = {GhostChoice::nearby}; });             // a ghost ticked

    bool undone = history.undo(now) && now.conductor.sections[1].variants.size() == 1 && history.undo(now) &&
                  now.conductor.sections.size() == 1 && history.undo(now) && parts(now) == parts(start) &&
                  !history.undo(now);
    report.expect(undone && now.conductor.loop && now.conductor.selected_first == -1 &&
                      now.conductor.sections[0].folded && now.instruments[0].others.size() == 1,
                  "three steps undone in order; choosing, looping and folding no step, the loop and the fold kept, a "
                  "selection past the cards let go");
    const bool redone = history.redo(now) && history.redo(now) && history.redo(now) && !history.redo(now);
    report.expect(redone && parts(now) == parts(three) && now.conductor.sections == three.conductor.sections &&
                      now.instruments == three.instruments && now.conductor.loop,
                  "redone in order, to where it was");

    history.begin_gesture(now);
    for (int step = 1; step < 8; ++step)
        change([step](Composition& c) { test::pan(c.instruments[0]).parts[0].pattern.hits[0].step = step; }); // dragged
    history.end_gesture(now);
    const Composition dragged = now;
    report.expect(history.undo(now) && parts(now)[0].pattern.hits[0].step == 0 && history.redo(now) &&
                      parts(now) == parts(dragged),
                  "a hit dragged through seven places: one step");

    history.begin_gesture(now);
    change([](Composition& c) { test::pan(c.instruments[0]).parts[0].pattern.hits[0].size = 0.9; });
    report.expect(history.undo(now) && parts(now)[0].pattern.hits[0].size != 0.9 && !history.in_gesture(),
                  "undone in the middle of a gesture: the gesture ended, then undone");

    history.undo(now);
    change([](Composition& c) { c.conductor.sections[0].name = "Intro"; });
    report.expect(!history.can_redo() && history.can_undo(), "a new change forgets what was undone");

    // a draft: the room changed twice in its dialog
    change([](Composition& c) { c.room_name = "Before"; });
    history.undo(now); // something to redo, before the draft
    const Composition drafted_from = now;
    history.begin_draft(now);
    change([](Composition& c) { c.room.size.x = 10.0; });
    change([](Composition& c) { c.room.size.y = 9.0; });
    const bool one_back = history.undo(now) && now.room.size.x == 10.0 && now.room.size.y != 9.0;
    const bool not_past = history.undo(now) && now == drafted_from && !history.undo(now) && now == drafted_from;
    report.expect(one_back && not_past, "a draft undone step by step, never past where it began");
    history.redo(now);
    change([](Composition& c) { c.room.size.y = 9.0; });
    history.drop_draft(now);
    report.expect(now == drafted_from && history.can_redo() && history.redo(now) && now.room_name == "Before" &&
                      history.undo(now),
                  "a draft dropped: no trace, what could be redone before it put back");
    const Composition kept_from = now;
    history.begin_draft(now);
    change([](Composition& c) { c.room.size.x = 12.0; });
    change([](Composition& c) { c.room.size.z = 4.0; });
    history.keep_draft(now);
    const Composition kept = now;
    report.expect(!history.in_draft() && history.undo(now) && now == kept_from && history.redo(now) && now == kept,
                  "a draft kept: one step, undone and redone whole");
    return report.finish();
}
