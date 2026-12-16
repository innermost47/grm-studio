// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// A hand pan's pattern compiled into gestures (instruments/handpan/pattern_compiler.hpp), against GRM Hand Pan
// v0.2.3's compiler, bit for bit: each strike on its beat, its flam's offset, its note, its velocity, where it is
// struck (a harmonic on the antinode of the mode its bend keeps), where its finger lies (a muted note where it struck,
// a harmonic's towards the other antinode); over grooves drawn at random in five signatures, flams of two and three
// fingers, every kind of hit. The hands are not chosen: a forced hand is kept, the others left to the player. A laid
// finger lifts after its length, within the loop (Anthony, 10/12/2026); a hit off the pattern or off the hand pan is
// not played.
#include <algorithm>
#include <cstddef>
#include <iterator>
#include <random>
#include <vector>

#include "grm_hand_pan/core/pattern_compiler.hpp"
#include "constants/handpan/scales.hpp"
#include "instruments/handpan/handpan_player.hpp"
#include "instruments/handpan/pattern_compiler.hpp"
#include "models/handpan/pattern.hpp"
#include "support/identical.hpp"
#include "support/test_report.hpp"

using namespace grms;
using namespace grms::handpan;

namespace
{
constexpr std::size_t INSTRUMENT = 2; // a hand pan of the session, not the first
constexpr int GROOVES = 40;
constexpr int HITS_PER_GROOVE = 48;

struct Signature
{
    int numerator, denominator, steps_per_beat;
};
constexpr Signature SIGNATURES[] = {{4, 4, 4}, {3, 4, 4}, {6, 8, 2}, {7, 8, 2}, {12, 8, 2}};

// the same groove for both: the studio's and the reference's
struct Groove
{
    Pattern studio;
    grmh::Pattern reference;
};

Groove draw(std::mt19937& random, const Signature& signature, int bars)
{
    Groove groove;
    groove.studio.signature = {signature.numerator, signature.denominator};
    groove.studio.steps_per_beat = signature.steps_per_beat;
    groove.studio.bars = bars;
    groove.reference.signature = {signature.numerator, signature.denominator};
    groove.reference.steps_per_beat = signature.steps_per_beat;
    groove.reference.bars = bars;
    const int steps = groove.studio.step_count();
    std::uniform_real_distribution<double> unit(0.0, 1.0), centred(-1.0, 1.0);
    std::uniform_int_distribution<int> step(0, steps - 1), field(0, SCALE_NOTES - 1), kind(0, 3), hand(0, 2),
        length(1, 6), flam(0, 5);
    for (int h = 0; h < HITS_PER_GROOVE; ++h)
    {
        PatternHit hit;
        hit.step = step(random);
        hit.field = field(random);
        hit.x = centred(random);
        hit.y = centred(random);
        hit.size = unit(random);
        hit.hand = static_cast<HandChoice>(hand(random));
        hit.kind = static_cast<HitKind>(kind(random));
        hit.length = length(random);
        hit.press = unit(random);
        const int copies = flam(random) == 0 ? 3 : flam(random) == 0 ? 2 : 1; // flams of three and of two fingers
        for (int c = 0; c < copies; ++c)
        {
            if (c > 0)
                hit.size = unit(random);
            groove.studio.hits.push_back(hit);
            groove.reference.hits.push_back({hit.step, hit.field, hit.x, hit.y, hit.size,
                                             static_cast<grmh::HandChoice>(hit.hand),
                                             static_cast<grmh::HitKind>(hit.kind)});
        }
    }
    return groove;
}

const std::vector<int> KURD(D_KURD.begin(), D_KURD.end());
} // namespace

int main()
{
    test::TestReport report("handpan_parts");

    test::Identical velocity;
    for (int i = 0; i <= 1000; ++i)
        velocity.compare(PatternCompiler::hit_velocity(i / 1000.0), grmh::PatternCompiler::hit_velocity(i / 1000.0));
    velocity.expect(report, "a circle's velocity = v0.2.3's");

    std::mt19937 random(27);
    test::Identical beat, offset, note, strike_velocity, struck, laid;
    bool hands_kept = true, counts = true, lifts = true, aimed = true;
    for (int g = 0; g < GROOVES; ++g)
    {
        const Groove groove = draw(random, SIGNATURES[static_cast<std::size_t>(g) % std::size(SIGNATURES)], 1 + g % 3);
        const std::vector<PartGesture> studio = PatternCompiler::compile(groove.studio, KURD, INSTRUMENT);
        const std::vector<grmh::ScheduledStrike> reference =
            grmh::PatternCompiler::compile(groove.reference, KURD, grmh::PlayerHands{});

        std::vector<const PartGesture*> strikes, lifted;
        for (const PartGesture& p : studio)
        {
            aimed = aimed && p.gesture.instrument == INSTRUMENT;
            (p.gesture.kind == TouchKind::lift ? lifted : strikes).push_back(&p);
        }
        // the reference's strikes and laid fingers, in its order: by step, field, the loudest first (its lifts on
        // the next touch are not the studio's)
        std::vector<const grmh::ScheduledStrike*> struck_reference, laid_reference;
        for (const grmh::ScheduledStrike& s : reference)
            if (s.kind == grmh::TouchKind::strike)
                struck_reference.push_back(&s);
            else if (s.kind == grmh::TouchKind::rest)
                laid_reference.push_back(&s);
        counts = counts && strikes.size() == struck_reference.size();
        std::size_t laying = 0;
        for (std::size_t i = 0; i < std::min(strikes.size(), struck_reference.size()); ++i)
        {
            const Gesture& s = strikes[i]->gesture;
            const grmh::ScheduledStrike& r = *struck_reference[i];
            beat.compare(strikes[i]->beat, r.beat);
            offset.compare(strikes[i]->offset, r.offset);
            note.compare(s.note, r.note);
            strike_velocity.compare(s.velocity, r.velocity);
            const TouchPoint where = s.bend != 0.0 ? HandpanPlayer::harmonic_strike(s.bend) : s.point;
            struck.compare(where.x, r.point.x);
            struck.compare(where.y, r.point.y);
            if (s.held) // a finger laid: the reference lays it before its strike, in the same order
            {
                const TouchPoint finger = s.bend != 0.0 ? HandpanPlayer::harmonic_finger(s.bend) : s.point;
                if (laying < laid_reference.size())
                {
                    laid.compare(finger.x, laid_reference[laying]->point.x);
                    laid.compare(finger.y, laid_reference[laying]->point.y);
                }
                ++laying;
            }
        }
        counts = counts && laying == laid_reference.size();

        // the hands: a forced one kept, the others the player's; each laid finger lifted after its length, in the loop
        std::size_t lifts_expected = 0;
        for (const PatternHit& h : groove.studio.hits)
            lifts_expected += h.kind != HitKind::strike ? 1 : 0;
        lifts = lifts && lifted.size() == lifts_expected;
        for (const PartGesture* s : strikes)
        {
            bool found = false;
            for (const PatternHit& h : groove.studio.hits)
                if (h.step * groove.studio.step_beats() == s->beat &&
                    KURD[static_cast<std::size_t>(h.field)] == s->gesture.note && h.hand == s->gesture.hand)
                    found = true;
            hands_kept = hands_kept && found;
        }
        for (const PatternHit& h : groove.studio.hits)
        {
            if (h.kind == HitKind::strike)
                continue;
            const double end = ((h.step + h.length) % groove.studio.step_count()) * groove.studio.step_beats();
            bool found = false;
            for (const PartGesture* l : lifted)
                found = found || (l->beat == end && l->gesture.note == KURD[static_cast<std::size_t>(h.field)]);
            lifts = lifts && found;
        }
    }
    report.expect(counts, "as many strikes and laid fingers as v0.2.3");
    beat.expect(report, "each strike's beat = v0.2.3's");
    offset.expect(report, "its flam's offset = v0.2.3's");
    note.expect(report, "its note = v0.2.3's");
    strike_velocity.expect(report, "its velocity = v0.2.3's (both hands alike)");
    struck.expect(report, "where it is struck = v0.2.3's (a harmonic on the antinode its bend keeps)");
    laid.expect(report, "where its finger lies = v0.2.3's (a muted note where it struck, a harmonic towards the other)");
    report.expect(hands_kept, "a forced hand kept, the others left to the player");
    report.expect(lifts, "each laid finger lifted after its length, within the loop");
    report.expect(aimed, "every gesture on the hand pan the part is for");

    Pattern off;
    off.hits = {{-1, 0}, {16, 0}, {0, 9}, {0, -1}, {3, 4}};
    const std::vector<PartGesture> kept = PatternCompiler::compile(off, KURD, 0);
    report.expect(kept.size() == 1 && kept[0].beat == 0.75 && kept[0].gesture.note == D_KURD[4],
                  "a hit off the pattern or off the hand pan is not played");

    Pattern looped;
    looped.hits = {{15, 1, 0.0, 0.0, 0.5, HandChoice::automatic, HitKind::muted, 3}, {15, 0}};
    const std::vector<PartGesture> wrapped = PatternCompiler::compile(looped, KURD, 0);
    report.expect(wrapped.size() == 3 && wrapped[0].gesture.kind == TouchKind::lift && wrapped[0].beat == 0.5 &&
                      wrapped[2].gesture.held && wrapped[2].gesture.press == 0.5,
                  "a muted note on the last step: pressed, held, lifted two steps into the next loop (first in the list)");
    return report.finish();
}
