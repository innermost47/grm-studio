// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// The changes the hand pan roll makes to a pattern (instruments/handpan/pattern_editor.hpp): a blank pattern takes the
// steps per beat its signature is offered with (sixteenths in 4/4, eighths in 6/8), its bars held within their bounds;
// a hit lands only on a step of the pattern and at most two on a step (two hands); the last drawn on a field found
// first; a hit removed; the hits past a shortened end dropped.
#include "instruments/handpan/pattern_editor.hpp"
#include "support/test_report.hpp"

using namespace grms;
using handpan::PatternEditor;

int main()
{
    test::TestReport report("pattern_editor");
    handpan::Pattern p = PatternEditor::blank({4, 4}, 2);
    report.expect(p.steps_per_beat == 4 && p.step_count() == 32 && p.hits.empty(), "4/4: sixteenths, two bars, blank");
    const handpan::Pattern eight = PatternEditor::blank({6, 8}, 1);
    report.expect(eight.steps_per_beat == 2 && eight.step_count() == 12, "6/8: two steps an eighth");
    report.expect(PatternEditor::blank({4, 4}, 0).bars == 1 && PatternEditor::blank({4, 4}, 99).bars == parts::SECTION_BARS_MAX,
                  "bars held within their bounds");
    report.expect(PatternEditor::steps_per_beat({11, 16}) == parts::STEPS_PER_BEAT_DEFAULT,
                  "a signature not offered: the default steps");

    report.expect(PatternEditor::add(p, {0, 0}) == 0u && PatternEditor::add(p, {0, 3}) == 1u, "two hits on a step");
    report.expect(!PatternEditor::add(p, {0, 5}) && p.hits.size() == 2, "a third on the same step refused");
    report.expect(!PatternEditor::add(p, {32, 1}) && !PatternEditor::add(p, {-1, 1}), "no hit past either end");

    PatternEditor::add(p, {20, 4});
    PatternEditor::add(p, {20, 4, 0.1});
    report.expect(PatternEditor::find(p, 20, 4) == 3u && !PatternEditor::find(p, 20, 5), "the last drawn found first");
    PatternEditor::remove(p, 3);
    PatternEditor::remove(p, 99);
    report.expect(p.hits.size() == 3 && PatternEditor::find(p, 20, 4) == 2u && PatternEditor::hits_at(p, 20) == 1,
                  "removed; nothing past the end");

    PatternEditor::set_bars(p, 1);
    report.expect(p.bars == 1 && p.hits.size() == 2 && PatternEditor::hits_at(p, 20) == 0,
                  "shortened: the hits past the end dropped");
    return report.finish();
}
