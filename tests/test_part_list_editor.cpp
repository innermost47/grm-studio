// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// An instrument's list of parts (session/parts/part_list_editor.hpp), on a hand pan's body: a new part blank, one bar
// of its signature, named after the first free number; a part duplicated at the end, its name marked, nothing else
// moved; renamed (never to nothing); another's content taken, its name kept; removed, the sections that played it
// resting, those playing a later one following it, another instrument's untouched. Its bars and signature changed on
// a hand pan's part and on a didgeridoo's, whose lanes loop into new bars and are cut to fewer.
#include <variant>
#include <vector>

#include "instruments/didgeridoo/didgeridoo_lanes.hpp"
#include "models/conductor.hpp"
#include "models/didgeridoo/didgeridoo_body.hpp"
#include "models/section.hpp"
#include "session/parts/part_list_editor.hpp"
#include "support/test_report.hpp"

using namespace grms;

int main()
{
    test::TestReport report("part_list_editor");

    InstrumentBody body = handpan::HandPanBody{};
    std::vector<handpan::HandPanPart>& parts = std::get<handpan::HandPanBody>(body).parts;
    const int first = PartListEditor::add(body, {6, 8});
    report.expect(first == 0 && parts[0].name == "Part 1" && parts[0].pattern.hits.empty() &&
                      parts[0].pattern.bars == 1 && parts[0].pattern.signature.numerator == 6 &&
                      parts[0].pattern.steps_per_beat == 2,
                  "a new part: blank, one bar of its signature, its steps those the signature is offered with");
    PartListEditor::add(body, {4, 4});
    PartListEditor::rename(body, 0, "Groove");
    report.expect(PartListEditor::add(body, {4, 4}) == 2 && parts[2].name == "Part 3",
                  "named after the first free number");
    PartListEditor::rename(body, 1, "");
    report.expect(parts[1].name == "Part 2", "never renamed to nothing");

    parts[0].pattern.hits = {{0, 0}};
    const int copy = PartListEditor::duplicate(body, 0);
    report.expect(copy == 3 && parts[3].name == "Groove copy" && parts[3].pattern == parts[0].pattern &&
                      parts[0].name == "Groove",
                  "duplicated at the end, its name marked, the others in place");
    report.expect(parts[static_cast<std::size_t>(PartListEditor::duplicate(body, 0))].name == "Groove copy 2" &&
                      PartListEditor::duplicate(body, 9) == -1,
                  "a second copy told apart; none of a part that is not");
    PartListEditor::take_content(body, 4, 2);
    report.expect(parts[4].name == "Groove copy 2" && parts[4].pattern == parts[2].pattern &&
                      PartListEditor::count(body) == 5 && PartListEditor::name(body, 4) == "Groove copy 2" &&
                      PartListEditor::name(body, 5).empty(),
                  "another's content taken, its name kept");
    PartListEditor::take_content(body, 4, 0);

    Conductor conductor;
    Section a, b, c;
    a.variants = {{{0, 2}}};
    b.variants = {{{1, 1}}};
    c.variants = {{{2, 0}}};
    conductor.sections = {a, b, c};
    PartListEditor::remove(body, conductor, 0, 1);
    report.expect(parts.size() == 4 && parts[1].name == "Part 3", "removed from the list");
    report.expect(conductor.sections[0].variants[0].parts == std::vector<int>{0, 2} &&
                      conductor.sections[1].variants[0].parts == std::vector<int>{Section::NO_PART, 1} &&
                      conductor.sections[2].variants[0].parts == std::vector<int>{1, 0},
                  "the section that played it rests, the one playing a later part follows it, another instrument's "
                  "parts untouched");

    // bars and signature, whatever the kind
    PartListEditor::set_bars(body, 0, 3);
    PartListEditor::set_signature(body, 0, {6, 8});
    report.expect(PartListEditor::bars(body, 0) == 3 && PartListEditor::signature(body, 0) == TimeSignature{6, 8} &&
                      parts[0].pattern.steps_per_beat == 2 && PartListEditor::bars(body, 9) == 0,
                  "a hand pan's part: three bars of 6/8, its steps those the signature is offered with");
    InstrumentBody blown = didgeridoo::DidgeridooBody{};
    PartListEditor::add(blown, {4, 4});
    auto& lanes = std::get<didgeridoo::DidgeridooBody>(blown).parts[0].lanes;
    lanes.knots[0][0] = 0.25; // a breath written at the start
    const std::size_t bar = lanes.knots[0].size();
    PartListEditor::set_bars(blown, 0, 2);
    const auto& longer = std::get<didgeridoo::DidgeridooBody>(blown).parts[0];
    report.expect(PartListEditor::bars(blown, 0) == 2 && longer.lanes.knots[0].size() == 2 * bar &&
                      longer.lanes.knots[0][bar] == 0.25 && didgeridoo::DidgeridooLanes::fits(longer),
                  "a didgeridoo's part two bars long: its lanes as long, the first bar looping into the second");
    PartListEditor::set_signature(blown, 0, {3, 4});
    report.expect(PartListEditor::signature(blown, 0) == TimeSignature{3, 4} &&
                      didgeridoo::DidgeridooLanes::fits(std::get<didgeridoo::DidgeridooBody>(blown).parts[0]),
                  "in 3/4: its lanes cut to two bars of three beats, still a part that holds");
    return report.finish();
}
