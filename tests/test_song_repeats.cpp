// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// The piece's concrete order (session/conductor/song_compiler.hpp, repeats): every repeat of every card in the order
// the piece plays them, each with the variant its card's order gives it, laid one after the other as the sections are
// (the same places as spans); the repeat playing at a place, none before the piece or past its end; the
// clock's beat that plays a place, looped or not; what plays at a beat, and how far through its repeat.
#include <vector>

#include "models/conductor.hpp"
#include "models/now_playing.hpp"
#include "models/section.hpp"
#include "session/conductor/song_compiler.hpp"
#include "support/test_report.hpp"

using namespace grms;

int main()
{
    test::TestReport report("song_repeats");

    Section intro;
    intro.name = "Intro";
    intro.bars = 2;
    Section outro;
    outro.name = "Outro";
    outro.bars = 1;
    outro.signature = {3, 4};
    outro.repeats = 3;
    outro.variants.push_back(SectionVariant{{1}});
    outro.order = {0, 0, 1};
    Conductor piece;
    piece.sections = {intro, outro};

    const std::vector<RepeatSpan> repeats = SongCompiler::repeats(piece);
    const std::vector<RepeatSpan> expected{
        {0, 0, 0, 0.0, 8.0}, {1, 0, 0, 8.0, 3.0}, {1, 1, 0, 11.0, 3.0}, {1, 2, 1, 14.0, 3.0}};
    report.expect(repeats == expected, "each repeat in the piece's order, its variant, where it lies");

    const std::vector<SectionSpan> spans = SongCompiler::spans(piece);
    report.expect(repeats.front().start == spans[0].start && repeats[1].start == spans[1].start &&
                      repeats.back().start + repeats.back().length == spans[1].start + spans[1].length,
                  "the repeats tile the sections where spans lays them");

    report.expect(SongCompiler::repeat_at(repeats, 0.0) == 0 && SongCompiler::repeat_at(repeats, 13.9) == 2 &&
                      SongCompiler::repeat_at(repeats, 14.0) == 3 && SongCompiler::repeat_at(repeats, -0.5) == -1 &&
                      SongCompiler::repeat_at(repeats, 17.0) == -1,
                  "the repeat playing at a place; none before the piece or past its end");

    report.expect(SongCompiler::repeats(Conductor{}).empty(), "no section: no repeat");

    // the clock's beat that plays a place: itself, or from the loop's start; none outside what is played
    Conductor looped = piece;
    looped.loop = true;
    looped.selected_first = looped.selected_last = 1;
    report.expect(SongCompiler::song_beat(piece, spans, 12.0) == 12.0 &&
                      SongCompiler::song_beat(looped, spans, 12.0) == 4.0 &&
                      SongCompiler::song_beat(looped, spans, 2.0) == -1.0 &&
                      SongCompiler::song_beat(piece, spans, 17.0) == -1.0,
                  "the clock's beat of a place: itself, or from the loop's start; none outside what is played");

    // what plays at a beat: the repeat there and how far through it, none while stopped
    const NowPlaying playing = SongCompiler::now(piece, 15.5, true);
    report.expect(playing.at == 3 && playing.repeat() == &playing.repeats[3] && playing.progress() == 0.5 &&
                      SongCompiler::now(piece, 15.5, false).repeat() == nullptr &&
                      SongCompiler::now(piece, 15.5, false).progress() == 0.0,
                  "what plays at a beat: its repeat, half through; nothing while stopped");
    return report.finish();
}
