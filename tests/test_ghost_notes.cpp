// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// What the roll shows of the others (session/parts/ghost_notes.hpp; Anthony, 16/12/2026): a card of two bars, its
// variant playing a one-bar part on the second instrument, the first resting. The card once
// (session/conductor/song_compiler.hpp, section_once): the part looped twice, nothing for the instrument resting. Each
// strike a note let ring, a muted hit as long as its finger stays; how hard, as loud as played; the pitch kept when the
// sort has one, none for a sort without (a shaker); a card that is not there plays nothing.
#include <vector>

#include "constants/midi.hpp"
#include "instruments/handpan/pattern_compiler.hpp"
#include "instruments/handpan/pattern_editor.hpp"
#include "models/compiled_part.hpp"
#include "models/conductor.hpp"
#include "models/ghost_note.hpp"
#include "models/section.hpp"
#include "session/conductor/song_compiler.hpp"
#include "session/parts/ghost_notes.hpp"
#include "support/test_report.hpp"

using namespace grms;

int main()
{
    test::TestReport report("ghost_notes");

    const std::vector<int> notes{50, 57, 58, 60, 62, 64, 65, 67, 69};
    handpan::Pattern pattern = handpan::PatternEditor::blank({4, 4}, 1); // sixteen steps of a quarter of a beat
    handpan::PatternHit struck;
    struck.size = 1.0;
    handpan::PatternHit muted;
    muted.step = 4;
    muted.field = 2;
    muted.kind = handpan::HitKind::muted;
    muted.length = 2;
    pattern.hits = {struck, muted};
    const std::vector<std::vector<CompiledPart>> parts{
        {}, {{handpan::PatternCompiler::compile(pattern, notes, 1, false), pattern.length_beats()}}};

    Section card;
    card.bars = 2;
    card.variants = {SectionVariant{{Section::NO_PART, 0}}};
    Conductor piece;
    piece.sections = {card};
    const std::vector<CompiledPart> songs = SongCompiler::section_once(piece, 0, 0, parts);
    report.expect(songs.size() == 2 && songs[0].gestures.empty() && !songs[1].gestures.empty(),
                  "the card once: the part playing, nothing for the instrument resting");

    const auto strength = [](double size) {
        return handpan::PatternCompiler::hit_velocity(size) / static_cast<double>(midi::VELOCITIES - 1);
    };
    const double loud = strength(1.0), soft = strength(muted.size);
    const std::vector<GhostNote> heard = GhostNotes::of(songs[1], 1, 3, true);
    const std::vector<GhostNote> expected{{1, 3, 0.0, 0.0, loud, 50.0}, {1, 3, 1.0, 0.5, soft, 58.0},
                                          {1, 3, 4.0, 0.0, loud, 50.0}, {1, 3, 5.0, 0.5, soft, 58.0}};
    report.expect(heard == expected, "each strike a note let ring, a muted one as long as its finger stays, looped "
                                     "over the card, as loud as played, at its pitch");

    bool none = true;
    for (const GhostNote& note : GhostNotes::of(songs[1], 1, 3, false))
        none = none && !note.pitch.has_value();
    report.expect(none && GhostNotes::of(songs[1], 1, 3, false).size() == expected.size(),
                  "a sort without a pitch: the same notes, none with a pitch");

    report.expect(SongCompiler::section_once(piece, 1, 0, parts)[1].gestures.empty(),
                  "a card that is not there: nothing played");
    return report.finish();
}
