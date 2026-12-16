// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// The changes the hand pan roll makes to a pattern (instruments/handpan/pattern_editor.hpp, GRM Hand Pan v0.2.3's): a
// blank pattern takes the steps per beat its signature is offered with; a step takes two hands at most (a harmonic
// both), a hit only on a step of the pattern; the last drawn on a field found first; a drag computed from the pattern
// as it began (moved, refused where it would not fit; louder, held within 0..1); a hit's kind left as it was where no
// hand is free; bars copied, pasted in place of what they held, cloned after themselves; the selection cloned after
// itself; hits past a shortened end dropped, and past the end of a new signature's bars.
#include <vector>

#include "instruments/handpan/pattern_editor.hpp"
#include "support/test_report.hpp"

using namespace grms;
using handpan::HitKind;
using handpan::PatternEditor;
using handpan::PatternHit;

namespace
{
PatternHit hit(int step, int field, HitKind kind = HitKind::strike)
{
    PatternHit h;
    h.step = step;
    h.field = field;
    h.kind = kind;
    return h;
}
} // namespace

int main()
{
    test::TestReport report("pattern_editor");
    handpan::Pattern p = PatternEditor::blank({4, 4}, 2);
    report.expect(p.steps_per_beat == 4 && p.step_count() == 32 && p.hits.empty(), "4/4: sixteenths, two bars, blank");
    const handpan::Pattern eight = PatternEditor::blank({6, 8}, 1);
    report.expect(eight.steps_per_beat == 2 && eight.step_count() == 12, "6/8: two steps an eighth");
    report.expect(PatternEditor::blank({4, 4}, 0).bars == 1 &&
                      PatternEditor::blank({4, 4}, 99).bars == parts::SECTION_BARS_MAX,
                  "bars held within their bounds");
    report.expect(PatternEditor::steps_per_beat({11, 16}) == parts::STEPS_PER_BEAT_DEFAULT,
                  "a signature not offered: the default steps");

    report.expect(PatternEditor::add(p, hit(0, 0)) == 0 && PatternEditor::add(p, hit(0, 3)) == 1, "two hits on a step");
    report.expect(PatternEditor::add(p, hit(0, 5)) < 0 && p.hits.size() == 2, "a third on the same step refused");
    report.expect(PatternEditor::add(p, hit(32, 1)) < 0 && PatternEditor::add(p, hit(-1, 1)) < 0,
                  "no hit past either end");
    report.expect(PatternEditor::add(p, hit(2, 4, HitKind::harmonic_octave)) == 2 &&
                      PatternEditor::add(p, hit(2, 1)) < 0,
                  "a harmonic takes both hands");

    PatternEditor::add(p, hit(20, 4));
    PatternHit flam = hit(20, 4);
    flam.x = 0.1;
    PatternEditor::add(p, flam);
    report.expect(PatternEditor::find(p, 20, 4) == 4 && PatternEditor::find(p, 20, 5) < 0, "the last drawn found first");

    const handpan::Pattern base = p;
    handpan::Pattern moved;
    report.expect(PatternEditor::move(moved, base, {3}, 1, 6, 0.5, 2.0) && moved.hits[3].step == 21 &&
                      moved.hits[3].field == 6 && moved.hits[3].x == 0.5 && moved.hits[3].y == 1.0,
                  "one hit moved onto a step and a field, held within its room");
    report.expect(!PatternEditor::move(moved, base, {3}, -18, -1, 0.0, 0.0) && moved == base,
                  "moved onto a step whose hands are taken: refused, the pattern as it began");
    report.expect(!PatternEditor::move(moved, base, {0, 1}, -1, -1, 0.0, 0.0) && moved == base,
                  "moved before the start: refused");
    PatternEditor::resize(moved, base, {0, 1}, 0.8);
    report.expect(moved.hits[0].size == 1.0 && moved.hits[1].size == 1.0 && moved.hits[2].size == base.hits[2].size,
                  "louder from the pattern as it began, held at the loudest");

    PatternEditor::set_kind(p, {0}, HitKind::harmonic_fifth);
    report.expect(p.hits[0].kind == HitKind::strike, "no harmonic where the other hand is taken");
    PatternEditor::set_kind(p, {0}, HitKind::muted);
    PatternEditor::set_length(p, {0}, 0);
    PatternEditor::set_press(p, {0}, 3.0);
    report.expect(p.hits[0].kind == HitKind::muted && p.hits[0].length == 1 && p.hits[0].press == 1.0,
                  "muted, its finger laid a step at least, pressing at most fully");

    // bars: the first bar copied onto the second in place of what it held, then cloned after itself
    handpan::Pattern bars = PatternEditor::blank({4, 4}, 4);
    PatternEditor::add(bars, hit(1, 1));
    PatternEditor::add(bars, hit(5, 2));
    PatternEditor::add(bars, hit(17, 7));
    PatternEditor::paste_bars(bars, PatternEditor::copy_bars(bars, {0}), {1});
    report.expect(bars.hits.size() == 4 && PatternEditor::find(bars, 17, 1) >= 0 && PatternEditor::find(bars, 21, 2) >= 0 &&
                      PatternEditor::find(bars, 17, 7) < 0,
                  "a bar pasted in place of what the other held");
    std::vector<int> filled;
    PatternEditor::clone_bars(bars, {0, 1}, filled);
    report.expect(filled == std::vector<int>{2, 3} && bars.hits.size() == 8 && PatternEditor::find(bars, 49, 1) >= 0,
                  "two bars cloned after themselves, the bars filled told");

    handpan::Pattern run = PatternEditor::blank({4, 4}, 1);
    PatternEditor::add(run, hit(0, 1));
    PatternEditor::add(run, hit(1, 2));
    const std::vector<int> copies = PatternEditor::clone(run, {0, 1});
    report.expect(copies == std::vector<int>{2, 3} && run.hits[2].step == 2 && run.hits[3].step == 3,
                  "the selection cloned right after itself");
    const std::vector<PatternHit> in_bar = PatternEditor::copy_in_bar(bars, PatternEditor::in_bars(bars, {1}));
    report.expect(in_bar.size() == 2 && in_bar[0].step == 1, "copied in its bar: its steps from the bar's start");

    PatternEditor::set_bars(bars, 1);
    report.expect(bars.bars == 1 && bars.hits.size() == 2, "shortened: the hits past the end dropped");
    PatternEditor::set_signature(run, {6, 8});
    report.expect(run.steps_per_beat == 2 && run.step_count() == 12 && run.hits.size() == 4,
                  "a new signature: its steps a beat");
    PatternEditor::set_signature(run, {2, 4});
    report.expect(run.step_count() == 8 && run.hits.size() == 4 && PatternEditor::playable(run),
                  "hits within the new bar kept");
    return report.finish();
}
