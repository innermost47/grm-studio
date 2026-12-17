// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// The usual edits between the cards (session/conductor/card_clipboard.hpp; Anthony, 16/12/2026): the cards selected
// copied and pasted after the selection (selected then), cut, duplicated (the same parts), cloned (their own copies of
// the parts, each copied once), removed; nothing selected: nothing copied, a paste at the end; a part gone pasted as a
// rest.
#include <vector>

#include "instruments/handpan/pattern_editor.hpp"
#include "models/composition.hpp"
#include "models/section.hpp"
#include "session/conductor/card_clipboard.hpp"
#include "session/conductor/conductor_editor.hpp"
#include "support/hand_pan_bodies.hpp"
#include "support/test_report.hpp"

using namespace grms;

namespace
{
Section card(const char* name, std::vector<SectionVariant> variants)
{
    Section s;
    s.name = name;
    s.variants = std::move(variants);
    return s;
}

std::vector<std::string> names(const Conductor& c)
{
    std::vector<std::string> out;
    for (const Section& s : c.sections)
        out.push_back(s.name);
    return out;
}
} // namespace

int main()
{
    test::TestReport report("card_clipboard");

    Composition c;
    c.instruments = {test::playing(
        {{"Groove", handpan::PatternEditor::blank({4, 4}, 1)}, {"Fill", handpan::PatternEditor::blank({4, 4}, 1)}})};
    const std::vector<handpan::HandPanPart>& parts = test::pan(c.instruments[0]).parts;
    c.conductor.sections = {card("A", {{{0}}}), card("B", {{{0}}, {{1}}}), card("C", {{{Section::NO_PART}}})};

    CardClipboard clipboard;
    report.expect(!clipboard.copy(c.conductor) && !CardClipboard::duplicate(c.conductor) && !clipboard.paste(c),
                  "nothing selected: nothing copied, duplicated or pasted");

    ConductorEditor::select(c.conductor, 0, 1);
    clipboard.copy(c.conductor);
    ConductorEditor::select(c.conductor, 2, 2);
    clipboard.paste(c);
    report.expect(names(c.conductor) == std::vector<std::string>{"A", "B", "C", "A", "B"} &&
                      c.conductor.selected_first == 3 && c.conductor.selected_last == 4 &&
                      c.conductor.sections[4] == c.conductor.sections[1],
                  "A and B copied, pasted after C, selected");

    ConductorEditor::select(c.conductor, 1, 1);
    CardClipboard::duplicate(c.conductor);
    report.expect(names(c.conductor) == std::vector<std::string>{"A", "B", "B", "C", "A", "B"} &&
                      c.conductor.selected_first == 2 && c.conductor.sections[2] == c.conductor.sections[1] &&
                      parts.size() == 2,
                  "B duplicated right after it, playing the same parts");

    CardClipboard::clone(c);
    const Section& clone = c.conductor.sections[3];
    report.expect(names(c.conductor)[3] == "B" && parts.size() == 4 && clone.part_of(0, 0) == 2 &&
                      clone.part_of(0, 1) == 3 && parts[2].name == "Groove 2" && parts[3].name == "Fill 2" &&
                      parts[2].pattern == parts[0].pattern,
                  "B cloned: its own copies of the groove and the fill (\"Groove 2\", \"Fill 2\")");

    ConductorEditor::select(c.conductor, 0, 3);
    CardClipboard::clone(c);
    report.expect(c.conductor.sections.size() == 11 && parts.size() == 8 &&
                      c.conductor.sections[4].part_of(0) == c.conductor.sections[5].part_of(0) &&
                      c.conductor.sections[4].part_of(0) != 0,
                  "cards sharing a part cloned together share its one copy");

    ConductorEditor::select(c.conductor, 4, 7);
    clipboard.cut(c.conductor);
    report.expect(c.conductor.sections.size() == 7 && c.conductor.selected_first == -1 && !clipboard.empty(),
                  "cut: removed, kept");
    clipboard.paste(c);
    report.expect(c.conductor.sections.size() == 11 && c.conductor.selected_first == 7 &&
                      c.conductor.selected_last == 10,
                  "nothing selected: pasted at the end");

    Composition other; // another project: one instrument with one part
    other.instruments = {test::playing({{"Only", handpan::PatternEditor::blank({4, 4}, 1)}})};
    ConductorEditor::select(c.conductor, 1, 1); // B plays parts 0 and 1
    clipboard.copy(c.conductor);
    clipboard.paste(other);
    report.expect(other.conductor.sections.size() == 1 && other.conductor.sections[0].part_of(0, 0) == 0 &&
                      other.conductor.sections[0].part_of(0, 1) == Section::NO_PART,
                  "a part that is not there pasted as a rest");

    ConductorEditor::select(c.conductor, 0, 2);
    CardClipboard::remove(c.conductor);
    report.expect(c.conductor.sections.size() == 8 && c.conductor.selected_first == -1, "removed");
    return report.finish();
}
