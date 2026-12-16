// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// The changes made to the conductor's cards (session/conductor/conductor_editor.hpp): sections added at the end and at
// a place, duplicated beside themselves, moved (and selected), removed (the selection cleared); bars and repeats held
// within their bounds; an instrument's part set on a section (the others resting), a removed part forgotten by every
// section and the later ones moved up; the loop over a selection given in either order; a new section named with the
// first free rehearsal letter; a section followed through moves, removals and insertions.
#include <string>
#include <vector>

#include "session/conductor/conductor_editor.hpp"
#include "support/test_report.hpp"

using namespace grms;

namespace
{
Section named(const std::string& name)
{
    Section s;
    s.name = name;
    return s;
}

std::string order(const Conductor& c)
{
    std::string names;
    for (const Section& s : c.sections)
        names += s.name;
    return names;
}
} // namespace

int main()
{
    test::TestReport report("conductor_editor");
    Conductor c;
    ConductorEditor::add(c, named("a"));
    ConductorEditor::add(c, named("c"));
    const int b = ConductorEditor::add(c, named("b"), 1);
    report.expect(order(c) == "abc" && b == 1, "added at the end, and at a place");

    const int copy = ConductorEditor::duplicate(c, 1);
    report.expect(order(c) == "abbc" && copy == 2 && ConductorEditor::duplicate(c, 9) == -1,
                  "duplicated beside itself; nothing past the end");

    ConductorEditor::move(c, 0, 3);
    report.expect(order(c) == "bbca" && c.selected_first == 3 && c.selected_last == 3, "moved to the end, selected");
    ConductorEditor::move(c, 2, 0);
    report.expect(order(c) == "cbba" && c.selected_first == 0, "moved to the front");
    ConductorEditor::move(c, 1, 99);
    report.expect(order(c) == "cbab", "moved past the end: last");

    ConductorEditor::select(c, 3, 1);
    ConductorEditor::set_loop(c, true);
    report.expect(c.selected_first == 1 && c.selected_last == 3 && c.loop, "a selection in either order, looped");
    ConductorEditor::remove(c, 0);
    report.expect(order(c) == "bab" && c.selected_first == -1, "removed, the selection cleared");

    ConductorEditor::set_bars(c, 0, 0);
    ConductorEditor::set_repeats(c, 1, 99);
    ConductorEditor::rename(c, 2, "coda");
    report.expect(c.sections[0].bars == 1 && c.sections[1].repeats == parts::SECTION_REPEATS_MAX &&
                      c.sections[2].name == "coda",
                  "bars and repeats held within their bounds, a section renamed");

    ConductorEditor::set_part(c, 0, 2, 3);
    ConductorEditor::set_part(c, 1, 2, 1);
    ConductorEditor::set_part(c, 2, 0, 3);
    report.expect(c.sections[0].variants[0].parts == std::vector<int>{Section::NO_PART, Section::NO_PART, 3} &&
                      c.sections[0].part_of(1) == Section::NO_PART && c.sections[0].part_of(7) == Section::NO_PART,
                  "a part set for the third instrument: the others rest");
    ConductorEditor::forget_part(c, 2, 1);
    report.expect(c.sections[0].part_of(2) == 2 && c.sections[1].part_of(2) == Section::NO_PART &&
                      c.sections[2].part_of(0) == 3,
                  "a part removed: the sections playing it rest, a later one moves up, another instrument's kept");
    Conductor letters;
    ConductorEditor::add(letters, named("A"));
    ConductorEditor::add(letters, named("C"));
    report.expect(ConductorEditor::next_name(letters) == "B" && ConductorEditor::next_name(Conductor{}) == "A",
                  "a new section named with the first free rehearsal letter");
    // a section followed through the changes (the one listened to while it is composed): A B C D
    report.expect(ConductorEditor::after_move(1, 1, 3) == 3 && ConductorEditor::after_move(2, 1, 3) == 1 &&
                      ConductorEditor::after_move(1, 3, 0) == 2 && ConductorEditor::after_move(0, 2, 3) == 0,
                  "a section followed when one is moved: itself, or those between shifted by one");
    report.expect(ConductorEditor::after_remove(2, 2) == -1 && ConductorEditor::after_remove(3, 1) == 2 &&
                      ConductorEditor::after_remove(0, 1) == 0 && ConductorEditor::after_insert(1, 1) == 2 &&
                      ConductorEditor::after_insert(0, 1) == 0,
                  "and when one is removed (gone with it) or put before it");
    return report.finish();
}
