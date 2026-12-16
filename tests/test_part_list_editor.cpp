// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// An instrument's list of parts (session/parts/part_list_editor.hpp): a new part blank, one bar of its signature,
// named after the first free number; a part duplicated at the end, its name marked, nothing else moved; renamed (never
// to nothing); removed, the sections that played it resting, those playing a later one following it, another
// instrument's untouched.
#include <vector>

#include "models/conductor.hpp"
#include "models/section.hpp"
#include "session/parts/part_list_editor.hpp"
#include "support/test_report.hpp"

using namespace grms;

int main()
{
    test::TestReport report("part_list_editor");

    PartListEditor::Parts parts;
    const int first = PartListEditor::add(parts, {6, 8});
    report.expect(first == 0 && parts[0].name == "Part 1" && parts[0].pattern.hits.empty() &&
                      parts[0].pattern.bars == 1 && parts[0].pattern.signature.numerator == 6 &&
                      parts[0].pattern.steps_per_beat == 2,
                  "a new part: blank, one bar of its signature, its steps those the signature is offered with");
    PartListEditor::add(parts, {4, 4});
    PartListEditor::rename(parts, 0, "Groove");
    report.expect(PartListEditor::add(parts, {4, 4}) == 2 && parts[2].name == "Part 3", "named after the first free number");
    PartListEditor::rename(parts, 1, "");
    report.expect(parts[1].name == "Part 2", "never renamed to nothing");

    parts[0].pattern.hits = {{0, 0}};
    const int copy = PartListEditor::duplicate(parts, 0);
    report.expect(copy == 3 && parts[3].name == "Groove copy" && parts[3].pattern == parts[0].pattern &&
                      parts[0].name == "Groove",
                  "duplicated at the end, its name marked, the others in place");
    report.expect(parts[static_cast<std::size_t>(PartListEditor::duplicate(parts, 0))].name == "Groove copy 2" &&
                      PartListEditor::duplicate(parts, 9) == -1,
                  "a second copy told apart; none of a part that is not");

    Conductor conductor;
    Section a, b, c;
    a.variants = {{{0, 2}}};
    b.variants = {{{1, 1}}};
    c.variants = {{{2, 0}}};
    conductor.sections = {a, b, c};
    PartListEditor::remove(parts, conductor, 0, 1);
    report.expect(parts.size() == 4 && parts[1].name == "Part 3", "removed from the list");
    report.expect(conductor.sections[0].variants[0].parts == std::vector<int>{0, 2} &&
                      conductor.sections[1].variants[0].parts == std::vector<int>{Section::NO_PART, 1} &&
                      conductor.sections[2].variants[0].parts == std::vector<int>{1, 0},
                  "the section that played it rests, the one playing a later part follows it, another instrument's "
                  "parts untouched");
    return report.finish();
}
