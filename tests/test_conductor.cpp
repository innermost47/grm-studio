// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// The conductor's piece as each instrument plays it (session/conductor/song_compiler.hpp). One instrument, each
// section one of its parts for as many bars, repeated, or a silence: GRM Hand Pan v0.2.3's arrangement bit for bit
// (each strike's beat, flam offset, note, velocity, place; where each section lies, which plays at a beat, the place
// heard in a loop), over pieces drawn at random, played through or looped on a selection. Two instruments: a part
// shorter than its section loops in it, a longer one is cut at its end, a finger still laid there is lifted at the end,
// an instrument resting plays nothing; a piece played once is not looped; where an instrument is in its part at
// each place of the piece. Variants: each repeat plays the variant its order says.
#include <algorithm>
#include <cstddef>
#include <random>
#include <vector>

#include "grm_hand_pan/core/arrangement_compiler.hpp"
#include "grm_hand_pan/core/pattern_library.hpp"
#include "constants/handpan/scales.hpp"
#include "instruments/handpan/pattern_compiler.hpp"
#include "models/compiled_part.hpp"
#include "models/conductor.hpp"
#include "models/handpan/pattern.hpp"
#include "session/conductor/song_compiler.hpp"
#include "support/identical.hpp"
#include "support/test_report.hpp"

using namespace grms;

namespace
{
constexpr int PARTS = 5;
const std::vector<int> KURD(handpan::D_KURD.begin(), handpan::D_KURD.end());

struct Signature
{
    int numerator, denominator, steps_per_beat;
};
constexpr Signature SIGNATURES[] = {{4, 4, 4}, {3, 4, 4}, {6, 8, 2}, {7, 8, 2}, {5, 4, 4}};

// `count` parts drawn at random, for both: the studio's patterns and the reference's library (bank 0)
std::vector<handpan::Pattern> draw(std::mt19937& random, grmh::PatternLibrary& library)
{
    std::vector<handpan::Pattern> patterns;
    std::uniform_int_distribution<int> field(0, handpan::SCALE_NOTES - 1), kind(0, 3), bars(1, 3),
        signature(0, static_cast<int>(std::size(SIGNATURES)) - 1);
    std::uniform_real_distribution<double> unit(0.0, 1.0), centred(-1.0, 1.0);
    for (int p = 0; p < PARTS; ++p)
    {
        const Signature& s = SIGNATURES[signature(random)];
        handpan::Pattern pattern;
        pattern.signature = {s.numerator, s.denominator};
        pattern.steps_per_beat = s.steps_per_beat;
        pattern.bars = bars(random);
        grmh::Pattern& reference = library.slot({0, p}).pattern;
        reference.signature = {s.numerator, s.denominator};
        reference.steps_per_beat = s.steps_per_beat;
        reference.bars = pattern.bars;
        std::uniform_int_distribution<int> step(0, pattern.step_count() - 1);
        for (int h = 0; h < 20; ++h)
        {
            handpan::PatternHit hit;
            hit.step = step(random);
            hit.field = field(random);
            hit.x = centred(random);
            hit.y = centred(random);
            hit.size = unit(random);
            hit.kind = static_cast<handpan::HitKind>(kind(random));
            pattern.hits.push_back(hit);
            reference.hits.push_back({hit.step, hit.field, hit.x, hit.y, hit.size, grmh::HandChoice::automatic,
                                      static_cast<grmh::HitKind>(hit.kind)});
        }
        patterns.push_back(pattern);
    }
    return patterns;
}

std::vector<CompiledPart> compiled(const std::vector<handpan::Pattern>& patterns, std::size_t instrument)
{
    std::vector<CompiledPart> parts;
    for (const handpan::Pattern& p : patterns)
        parts.push_back({handpan::PatternCompiler::compile(p, KURD, instrument, false), p.length_beats()});
    return parts;
}

std::vector<const PartGesture*> strikes(const CompiledPart& song)
{
    std::vector<const PartGesture*> out;
    for (const PartGesture& g : song.gestures)
        if (g.gesture.kind == TouchKind::strike)
            out.push_back(&g);
    return out;
}
} // namespace

int main()
{
    test::TestReport report("conductor");

    // ---- one instrument = v0.2.3's arrangement
    std::mt19937 random(5);
    test::Identical beat, offset, note, velocity, place, spans, playing, heard;
    bool counts = true, loops = true;
    for (int piece = 0; piece < 30; ++piece)
    {
        grmh::PatternLibrary library;
        const std::vector<handpan::Pattern> patterns = draw(random, library);
        std::uniform_int_distribution<int> which(-1, PARTS - 1), count(1, 3), sections(1, 8);
        Conductor conductor;
        grmh::Arrangement arrangement;
        const int n = sections(random);
        for (int i = 0; i < n; ++i)
        {
            const int part = which(random);
            const int repeats = count(random);
            Section section;
            grmh::ArrangementBlock block;
            block.count = repeats;
            section.repeats = repeats;
            if (part < 0) // a silence: bars of a signature
            {
                const Signature& s = SIGNATURES[static_cast<std::size_t>(i) % std::size(SIGNATURES)];
                section.signature = {s.numerator, s.denominator};
                block.rest = true;
                block.signature = {s.numerator, s.denominator};
            }
            else // the part for its own length
            {
                const handpan::Pattern& p = patterns[static_cast<std::size_t>(part)];
                section.variants = {{{part}}};
                section.signature = p.signature;
                section.bars = p.bars;
                block.slot = {0, part};
            }
            conductor.sections.push_back(section);
            arrangement.blocks.push_back(block);
        }
        if (piece % 3 != 0)
        {
            conductor.loop = arrangement.loop = true;
            conductor.selected_first = arrangement.selected_first = piece % 2 == 0 ? -1 : n / 3;
            conductor.selected_last = arrangement.selected_last = piece % 2 == 0 ? -1 : n - 1;
        }
        const std::vector<std::vector<CompiledPart>> parts{compiled(patterns, 0)};
        const std::vector<CompiledPart> songs = SongCompiler::compile(conductor, parts);
        const grmh::CompiledPattern reference =
            grmh::ArrangementCompiler::compile(arrangement, library, KURD, grmh::PlayerHands{});
        const std::vector<const PartGesture*> studio = strikes(songs[0]);
        std::vector<const grmh::ScheduledStrike*> theirs;
        for (const grmh::ScheduledStrike& s : reference.strikes)
            if (s.kind == grmh::TouchKind::strike)
                theirs.push_back(&s);
        counts = counts && studio.size() == theirs.size();
        loops = loops && songs[0].loop == reference.loop;
        spans.compare(songs[0].length_beats, reference.length_beats);
        for (std::size_t i = 0; i < std::min(studio.size(), theirs.size()); ++i)
        {
            beat.compare(studio[i]->beat, theirs[i]->beat);
            offset.compare(studio[i]->offset, theirs[i]->offset);
            note.compare(studio[i]->gesture.note, theirs[i]->note);
            velocity.compare(studio[i]->gesture.velocity, theirs[i]->velocity);
            if (studio[i]->gesture.bend == 0.0)
            {
                place.compare(studio[i]->gesture.point.x, theirs[i]->point.x);
                place.compare(studio[i]->gesture.point.y, theirs[i]->point.y);
            }
        }
        const std::vector<SectionSpan> ours = SongCompiler::spans(conductor);
        const std::vector<grmh::BlockSpan> theirs_spans = grmh::ArrangementCompiler::spans(arrangement, library);
        for (std::size_t i = 0; i < ours.size(); ++i)
        {
            spans.compare(ours[i].start, theirs_spans[i].start);
            spans.compare(ours[i].length, theirs_spans[i].length);
        }
        for (double b = 0.0; b < 2.0 * songs[0].length_beats + 1.0; b += 0.37)
        {
            const double here = SongCompiler::song_place(conductor, ours, b);
            heard.compare(here, grmh::ArrangementCompiler::song_place(arrangement, theirs_spans, b));
            playing.compare(SongCompiler::section_at(ours, here), grmh::ArrangementCompiler::block_at(theirs_spans, here));
        }
    }
    report.expect(counts && loops, "as many strikes as v0.2.3's arrangement, looped as it is");
    beat.expect(report, "each strike's beat in the piece = v0.2.3's");
    offset.expect(report, "its flam's offset = v0.2.3's");
    note.expect(report, "its note = v0.2.3's");
    velocity.expect(report, "its velocity = v0.2.3's");
    place.expect(report, "where it is struck = v0.2.3's");
    spans.expect(report, "where each section lies, and the piece's length = v0.2.3's");
    heard.expect(report, "the place heard at a beat, looped or not = v0.2.3's");
    playing.expect(report, "the section playing there = v0.2.3's block");

    // ---- two instruments
    handpan::Pattern groove; // one bar of 4/4: a strike on each beat
    groove.hits = {{0, 0}, {4, 1}, {8, 2}, {12, 3}};
    handpan::Pattern long_fill; // two bars, a muted note on the last step of the first, held 8 steps
    long_fill.bars = 2;
    long_fill.hits = {{15, 4, 0.0, 0.0, 0.5, HandChoice::automatic, handpan::HitKind::muted, 8}, {20, 5}};
    Conductor two;
    Section verse;
    verse.name = "verse";
    verse.bars = 4;
    verse.variants = {{{0, Section::NO_PART}}};
    Section bridge;
    bridge.name = "bridge";
    bridge.bars = 1;
    bridge.repeats = 2;
    bridge.variants = {{{0, 0}}};
    two.sections = {verse, bridge};
    const std::vector<std::vector<CompiledPart>> both{compiled({groove}, 0), compiled({long_fill}, 1)};
    const std::vector<CompiledPart> songs = SongCompiler::compile(two, both);
    const std::vector<const PartGesture*> first = strikes(songs[0]), second = strikes(songs[1]);
    bool looped_in = first.size() == 4 * 4 + 2 * 4;
    for (std::size_t i = 0; i < first.size() && looped_in; ++i)
        looped_in = first[i]->beat == static_cast<double>(i) && first[i]->gesture.instrument == 0;
    report.expect(looped_in, "a one-bar part loops through its four-bar section, then twice through the bridge");
    bool cut = second.size() == 2 && second[0]->beat == 16.0 + 3.75 && second[1]->beat == 20.0 + 3.75;
    std::size_t lifts = 0;
    for (const PartGesture& g : songs[1].gestures)
        if (g.gesture.kind == TouchKind::lift)
            lifts += g.beat == 20.0 || g.beat == 24.0 ? 1 : 0;
    report.expect(cut && lifts == 2,
                  "a two-bar part in a one-bar section: cut at its end, its muted note lifted there, each time");
    report.expect(songs[0].length_beats == 24.0 && songs[1].length_beats == 24.0 && !songs[0].loop,
                  "every instrument's piece as long as the sections, rests included, played once");
    const std::vector<SectionSpan> two_spans = SongCompiler::spans(two);
    report.expect(SongCompiler::part_beat(two, two_spans, 6.5, 0, 0, 4.0) == 2.5 &&
                      SongCompiler::part_beat(two, two_spans, 21.0, 1, 0, 8.0) == 1.0 &&
                      SongCompiler::part_beat(two, two_spans, 6.5, 1, 0, 8.0) == -1.0 &&
                      SongCompiler::part_beat(two, two_spans, 6.5, 0, 1, 4.0) == -1.0 &&
                      SongCompiler::part_beat(two, two_spans, 30.0, 0, 0, 4.0) == -1.0,
                  "where an instrument is in its part: looped in its section, again at each repeat; -1 resting, in "
                  "another part, after the piece");
    report.expect(SongCompiler::compile(Conductor{}, both)[0].gestures.empty(), "no section: nothing played");

    // ---- variants: a bridge played four times, A A A B, B a fill (the groove's first instrument, a run on the other)
    handpan::Pattern fill;
    fill.hits = {{0, 5}, {2, 6}, {4, 7}, {6, 8}};
    Conductor varied;
    Section four = bridge;
    four.repeats = 4;
    four.variants = {{{0, Section::NO_PART}}, {{1, Section::NO_PART}}};
    four.order = {0, 0, 0, 1};
    varied.sections = {four};
    const std::vector<std::vector<CompiledPart>> grooved{compiled({groove, fill}, 0)};
    const std::vector<CompiledPart> varied_song = SongCompiler::compile(varied, grooved);
    const std::vector<const PartGesture*> played = strikes(varied_song[0]);
    bool in_order = played.size() == 3 * 4 + 4;
    for (std::size_t i = 0; i < played.size() && in_order; ++i)
        in_order = i < 12 ? played[i]->beat == static_cast<double>(i) && played[i]->gesture.note == KURD[i % 4]
                          : played[i]->beat == 12.0 + 0.5 * static_cast<double>(i - 12) &&
                                played[i]->gesture.note == KURD[5 + i - 12];
    const std::vector<SectionSpan> varied_spans = SongCompiler::spans(varied);
    report.expect(in_order && SongCompiler::part_beat(varied, varied_spans, 13.0, 0, 1, 4.0) == 1.0 &&
                      SongCompiler::part_beat(varied, varied_spans, 13.0, 0, 0, 4.0) == -1.0 &&
                      SongCompiler::part_beat(varied, varied_spans, 5.0, 0, 0, 4.0) == 1.0,
                  "variants: each repeat plays the variant its order says (A A A B, the fill last); where each part is");
    return report.finish();
}
