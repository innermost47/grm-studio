// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// The variants of a card (session/conductor/variant_editor.hpp; Anthony, 16/12/2026): a new variant takes up the parts
// of the one it comes from, copied and named after them ("Groove B"), so that changing one leaves the other; a rest
// stays a rest; no more than four; a variant copied onto another slot replaces what it played (in place when only it
// played it); no other card changes.
// The order: the variant each repeat plays, a removed variant's repeats back to A (session/conductor/conductor_editor.hpp).
#include <vector>

#include "instruments/handpan/pattern_editor.hpp"
#include "models/composition.hpp"
#include "models/section.hpp"
#include "session/conductor/conductor_editor.hpp"
#include "session/conductor/variant_editor.hpp"
#include "support/hand_pan_bodies.hpp"
#include "support/test_report.hpp"

using namespace grms;

int main()
{
    test::TestReport report("variant_editor");

    handpan::HandPanPart groove{"Groove", handpan::PatternEditor::blank({4, 4}, 1)};
    groove.pattern.hits = {{0, 0}};
    Composition c;
    c.instruments = {test::playing({groove}), test::playing({})}; // a hand pan with a groove, another with nothing
    std::vector<handpan::HandPanPart>& parts = test::pan(c.instruments[0]).parts;
    Section verse, chorus;
    verse.variants = {{{0, Section::NO_PART}}};
    verse.repeats = 4;
    chorus.variants = {{{0, Section::NO_PART}}};
    c.conductor.sections = {verse, chorus};

    const int b = VariantEditor::add(c, 0, 0);
    const Section& made = c.conductor.sections[0];
    report.expect(b == 1 && made.variant_count() == 2 && made.part_of(0, 1) == 1 && made.part_of(1, 1) == Section::NO_PART &&
                      parts.size() == 2 && parts[1].name == "Groove B" &&
                      parts[1].pattern == groove.pattern,
                  "a new variant: the parts of A copied (\"Groove B\"), a rest a rest");
    parts[1].pattern.hits.push_back({12, 3});
    report.expect(parts[0].pattern == groove.pattern && c.conductor.sections[1].part_of(0) == 0,
                  "the copy changed alone; the other card still plays the groove");

    report.expect(VariantEditor::add(c, 0, 1) == 2 && parts[2].name == "Groove C" &&
                      parts[2].pattern == parts[1].pattern,
                  "a variant of B: named after the groove, not \"Groove B C\"");
    report.expect(VariantEditor::add(c, 0, 0) == 3 && VariantEditor::add(c, 0, 0) == -1 &&
                      c.conductor.sections[0].variant_count() == 4,
                  "four variants at most");

    const std::size_t before = parts.size();
    report.expect(VariantEditor::copy(c, 0, 1, 3) == 3 && c.conductor.sections[0].variant_count() == 4 &&
                      parts.size() == before &&
                      parts[static_cast<std::size_t>(c.conductor.sections[0].part_of(0, 3))].pattern ==
                          parts[1].pattern &&
                      parts[static_cast<std::size_t>(c.conductor.sections[0].part_of(0, 3))].name == "Groove D",
                  "B copied onto D: D's own part takes B's hits in place, no part left over");
    Section shared = c.conductor.sections[0];
    c.conductor.sections.push_back(shared); // a card that plays the same parts: D's no longer only D's
    const std::size_t shared_before = parts.size();
    report.expect(VariantEditor::copy(c, 0, 0, 3) == 3 && parts.size() == shared_before + 1 &&
                      parts[static_cast<std::size_t>(c.conductor.sections[2].part_of(0, 3))].pattern ==
                          parts[1].pattern,
                  "a part another card plays too: copied, not changed under that card");
    c.conductor.sections.pop_back();
    report.expect(VariantEditor::copy(c, 0, 1, 1) == -1 && VariantEditor::copy(c, 0, 7, 0) == -1 &&
                      VariantEditor::copy(c, 5, 0, 1) == -1,
                  "a variant copied onto itself, or one that is not there: nothing");

    Conductor& conductor = c.conductor;
    ConductorEditor::set_order(conductor, 0, 3, 1);
    ConductorEditor::set_order(conductor, 0, 2, 3);
    const Section& ordered = conductor.sections[0];
    report.expect(ordered.variant_at(0) == 0 && ordered.variant_at(1) == 0 && ordered.variant_at(2) == 3 &&
                      ordered.variant_at(3) == 1 && ordered.variant_at(9) == 0,
                  "the order: A A D B, A past it");
    ConductorEditor::set_order(conductor, 0, 1, 9);
    report.expect(conductor.sections[0].variant_at(1) == 0, "a variant the card does not have: refused");
    ConductorEditor::remove_variant(conductor, 0, 1);
    report.expect(conductor.sections[0].variant_count() == 3 && conductor.sections[0].variant_at(3) == 0 &&
                      conductor.sections[0].variant_at(2) == 2,
                  "B removed: its repeat plays A, D's follows it (now C)");
    ConductorEditor::remove_variant(conductor, 1, 0);
    report.expect(conductor.sections[1].variant_count() == 1, "the last variant of a card never removed");
    return report.finish();
}
