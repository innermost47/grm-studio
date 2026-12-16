// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// A part rehearsed by its player (instruments/handpan/part_rehearsal.hpp), on a three-field hand pan at 48 kHz (the
// ding in the middle, a field on each side): each side by its hand; dings on the beats in turn, the loop taken up as it
// ends (the last pass told); a hand forced on a hit it cannot reach in time refuses it, an automatic hit is given to
// the other hand; a harmonic told by the hand that strikes it; the arm's travel between two fields refuses a hit the
// finger alone would play; a hit on a field the hand pan does not have is not played. One player at two hand pans: a
// hand that has just struck the other refuses a hit it would play alone. A stand that leaves the hand pan the left
// hand alone (ticket 33): every hit by it, one forced on the right refused.
#include <cstddef>
#include <optional>
#include <vector>

#include "instruments/handpan/part_rehearsal.hpp"
#include "instruments/handpan/pattern_compiler.hpp"
#include "instruments/handpan/pattern_editor.hpp"
#include "models/hand.hpp"
#include "models/limb.hpp"
#include "models/limb_set.hpp"
#include "models/handpan/pattern.hpp"
#include "models/handpan/rehearsed_pan.hpp"
#include "models/handpan/sound_model.hpp"
#include "models/player_hands.hpp"
#include "models/touch_target.hpp"
#include "modules/players/two_hands.hpp"
#include "support/test_report.hpp"

using namespace grms;
using handpan::PatternHit;

namespace
{
constexpr double RATE = 48000.0;
constexpr double SLOW = 60.0, FAST = 240.0; // BPM: a sixteenth 250 ms, then 62.5 ms (a finger needs ~160 ms [H24])
constexpr int DING = 0, LEFT = 1, RIGHT = 2;

handpan::SoundModel three_fields()
{
    handpan::SoundModel sound;
    sound.sample_rate = RATE;
    sound.field_count = 3;
    sound.fields[0].note = 50;
    sound.fields[1].note = 57;
    sound.fields[1].position = -0.8;
    sound.fields[2].note = 60;
    sound.fields[2].position = 0.8;
    return sound;
}

handpan::Pattern bar(std::vector<PatternHit> hits)
{
    handpan::Pattern pattern = handpan::PatternEditor::blank({4, 4}, 1);
    pattern.hits = std::move(hits);
    return pattern;
}

PatternHit hit(int step, int field, HandChoice hand = HandChoice::automatic,
               handpan::HitKind kind = handpan::HitKind::strike)
{
    PatternHit h;
    h.step = step;
    h.field = field;
    h.size = 0.5;
    h.hand = hand;
    h.kind = kind;
    return h;
}

using Told = std::vector<std::optional<Hand>>;

Told rehearse(const handpan::Pattern& pattern, double tempo, const std::vector<TouchTarget>& targets = {},
              LimbSet limbs = TwoHands::limbs())
{
    return handpan::PartRehearsal::hands(pattern, three_fields(), PlayerHands{}, targets, limbs, tempo);
}
} // namespace

int main()
{
    test::TestReport report("part_rehearsal");
    const std::optional<Hand> left = Hand::left, right = Hand::right, refused;

    report.expect(rehearse(bar({hit(0, RIGHT), hit(4, LEFT), hit(8, RIGHT)}), SLOW) == Told{right, left, right},
                  "each side by its hand");
    report.expect(rehearse(bar({hit(0, DING), hit(4, DING), hit(8, DING), hit(12, DING)}), SLOW) ==
                      Told{right, left, right, left},
                  "dings on the beats in turn, the strong hand first, taken up so as the loop comes round");
    report.expect(rehearse(bar({hit(0, DING), hit(4, DING), hit(8, DING)}), SLOW) == Told{left, right, left},
                  "three dings in a loop: the last pass starts with the hand the one before did not end with");

    report.expect(rehearse(bar({hit(0, RIGHT, HandChoice::right), hit(1, RIGHT, HandChoice::right)}), FAST) ==
                      Told{right, refused},
                  "a hand forced on a hit its finger cannot reach in time refuses it");
    report.expect(rehearse(bar({hit(0, RIGHT), hit(1, RIGHT)}), FAST) == Told{right, left},
                  "an automatic hit is given to the other hand");
    report.expect(rehearse(bar({hit(0, RIGHT), hit(1, RIGHT), hit(2, RIGHT)}), FAST) == Told{right, left, refused},
                  "a third hit with both fingers still recovering is refused");
    report.expect(rehearse(bar({hit(0, RIGHT, HandChoice::right), hit(1, RIGHT, HandChoice::right)}), SLOW) ==
                      Told{right, right},
                  "the same hit slow enough: played");

    report.expect(rehearse(bar({hit(0, DING, HandChoice::automatic, handpan::HitKind::harmonic_octave)}), SLOW) ==
                      Told{right},
                  "a harmonic told by the hand that strikes it");
    report.expect(rehearse(bar({hit(0, DING, HandChoice::automatic, handpan::HitKind::harmonic_octave),
                                hit(0, RIGHT)}),
                           SLOW)[1] == refused,
                  "a harmonic takes both hands: nothing else at its step");

    // fields 0.6 m apart, 5 cm wide: Fitts' arm needs 12.8 + 94.7 log2(24) = 447 ms [MK92], more than a sixteenth at
    // 60 BPM, less than two
    const std::vector<TouchTarget> far{{{0.4, 0.0, 0.8}, 0.05}, {{0.4, 0.3, 0.8}, 0.05}, {{0.4, -0.3, 0.8}, 0.05}};
    report.expect(rehearse(bar({hit(0, LEFT, HandChoice::right), hit(1, RIGHT, HandChoice::right)}), SLOW, far) ==
                      Told{right, refused},
                  "the arm's travel from one field to another refuses a hit the finger alone would play");
    report.expect(rehearse(bar({hit(0, LEFT, HandChoice::right), hit(2, RIGHT, HandChoice::right)}), SLOW, far) ==
                      Told{right, right},
                  "and plays it once the arm is there");

    report.expect(rehearse(bar({hit(0, 7)}), SLOW) == Told{refused}, "a field the hand pan does not have: not played");

    // one player, two hand pans: what the other plays takes the hands it takes
    const handpan::SoundModel first = three_fields(), second = three_fields();
    const auto both = [&](const handpan::Pattern& on_first, const handpan::Pattern& on_second) {
        const std::vector<int> notes{50, 57, 60};
        const std::vector<handpan::RehearsedPan> pans{
            {&first, {}, {handpan::PatternCompiler::compile(on_first, notes, 0), on_first.length_beats()}},
            {&second, {}, {handpan::PatternCompiler::compile(on_second, notes, 1), on_second.length_beats()}}};
        return handpan::PartRehearsal::hands(pans, 1, on_second.hits.size(), PlayerHands{}, FAST);
    };
    const handpan::Pattern second_part = bar({hit(1, RIGHT, HandChoice::right)});
    report.expect(both(bar({}), second_part) == Told{right} &&
                      both(bar({hit(0, RIGHT, HandChoice::right)}), second_part) == Told{refused},
                  "two hand pans of one player: a hit the right hand plays alone is refused when it has just struck "
                  "the other hand pan");

    report.expect(rehearse(bar({hit(0, RIGHT), hit(4, DING), hit(8, LEFT, HandChoice::right)}), SLOW, {},
                           {Limb::left_hand}) == Told{left, left, refused},
                  "a stand that leaves the hand pan the left hand alone: every hit by it, one forced on the right "
                  "refused");
    return report.finish();
}
