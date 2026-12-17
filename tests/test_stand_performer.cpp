// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// A player holding instruments of two kinds (session/players/stand_performer.hpp), each kind played by a part of them
// that only records what it is asked (the hand pan's hands and the didgeridoo's mouth stand in for them): a gesture
// for one of the stand's instruments reaches the part playing it, as which of its instruments; one for any instrument
// the part that has its note, the first when none has it; who they are reaches every part, where each instrument
// stands and the limbs it is played with the part playing it, in its order; the graph waits for the first finger any
// part waits for, and only what is due runs; the refusals of every part are counted together; what the parts did is
// told through the player in the order it was played. A stand without instruments refuses every gesture. Two hand
// pans and the sessions' kinds (session/kinds/session_kinds.hpp): one part, the hand pans' hands.
#include <cstddef>
#include <cstdint>
#include <memory>
#include <optional>
#include <utility>
#include <vector>

#include "models/handpan/hand_pan_body.hpp"
#include "models/instrument_body.hpp"
#include "models/limb.hpp"
#include "models/limb_set.hpp"
#include "models/player_hands.hpp"
#include "models/player_reach.hpp"
#include "models/stand_limbs.hpp"
#include "models/touch_target.hpp"
#include "session/kinds/session_kinds.hpp"
#include "session/players/stand_performer.hpp"
#include "session/voices/handpan_voice.hpp"
#include "support/test_report.hpp"

using namespace grms;

namespace
{
// a part of a player: what it is asked, recorded; its note, the sample it waits for and its refusals set by the test
class RecordingPart final : public InstrumentPlayer
{
public:
    RecordingPart(std::vector<std::size_t> instruments, int note) : instruments_(std::move(instruments)), note_(note) {}

    void set_hands(const PlayerHands& told) override { hands = told; }
    void set_reach(const PlayerReach& told) override { reach = told; }
    void set_limbs(const StandLimbs& told) override { limbs = told; }
    bool has_note(int note) const override { return note == note_; }
    const std::vector<std::size_t>& instruments() const override { return instruments_; }
    void update() override { ++updated; }

    // each gesture told back as played on the instrument it was for
    void play(const Gesture& gesture, std::optional<std::size_t> instrument, std::int64_t now) override
    {
        asked.push_back(instrument);
        tell({instrument ? instruments_.at(*instrument) : 0, now, gesture.note, gesture.kind, gesture.velocity, {},
              std::nullopt, 0.0, false});
    }

    void let_go(std::int64_t now) override { let_go_at = now; }
    std::optional<std::int64_t> next_due() const override { return due; }
    void run_due(std::int64_t now) override
    {
        ran.push_back(now);
        due.reset();
    }
    std::uint64_t refused() override { return std::exchange(refusals, 0); }

    PlayerHands hands{};
    PlayerReach reach{};
    StandLimbs limbs{};
    int updated = 0;
    std::vector<std::optional<std::size_t>> asked;
    std::optional<std::int64_t> let_go_at, due;
    std::vector<std::int64_t> ran;
    std::uint64_t refusals = 0;

private:
    std::vector<std::size_t> instruments_;
    int note_ = 0;
};

Gesture note(int n)
{
    Gesture gesture;
    gesture.note = n;
    gesture.velocity = 90;
    return gesture;
}

TouchTarget at(double x)
{
    return {{x, 0.0, 1.0}, 0.2};
}
} // namespace

int main()
{
    test::TestReport report("stand_performer");

    // the stand's instruments in its order: project instruments 4 (a hand pan), 7 (a didgeridoo), 9 (a hand pan)
    auto owned_hands = std::make_unique<RecordingPart>(std::vector<std::size_t>{4, 9}, 62);
    auto owned_mouth = std::make_unique<RecordingPart>(std::vector<std::size_t>{7}, 38);
    RecordingPart& hands = *owned_hands;
    RecordingPart& mouth = *owned_mouth;
    std::vector<std::unique_ptr<InstrumentPlayer>> parts;
    parts.push_back(std::move(owned_hands));
    parts.push_back(std::move(owned_mouth));
    StandPerformer player(std::move(parts), {4, 7, 9}, {{0, 0}, {1, 0}, {0, 1}});

    report.expect(player.instruments() == std::vector<std::size_t>{4, 7, 9}, "the stand's instruments, in its order");

    player.play(note(50), 2, 10);
    player.play(note(38), 1, 11);
    report.expect(hands.asked == std::vector<std::optional<std::size_t>>{1} &&
                      mouth.asked == std::vector<std::optional<std::size_t>>{0},
                  "a gesture for the stand's third instrument: its second hand pan; for its second: the didgeridoo");

    player.play(note(38), std::nullopt, 12);
    player.play(note(62), std::nullopt, 13);
    player.play(note(70), std::nullopt, 14);
    report.expect(mouth.asked.size() == 2 && !mouth.asked[1] && hands.asked.size() == 3 && !hands.asked[1] &&
                      !hands.asked[2],
                  "a gesture for any instrument: to the part that has its note, the first part when none has it");

    std::vector<std::int64_t> told;
    while (const std::optional<PlayedTouch> touch = player.played())
        told.push_back(touch->sample);
    report.expect(told == std::vector<std::int64_t>{10, 11, 12, 13, 14} && !hands.played() && !mouth.played(),
                  "what the parts did told through the player, in the order it was played");

    PlayerHands left_handed;
    left_handed.handedness = Handedness::left_handed;
    player.set_hands(left_handed);
    player.set_reach({{{at(1.0)}, {at(2.0)}, {at(3.0)}}});
    player.set_limbs({{LimbSet{Limb::left_hand}, LimbSet{Limb::mouth}, LimbSet{Limb::right_hand}}});
    report.expect(hands.hands == left_handed && mouth.hands == left_handed, "who they are: told to every part");
    report.expect(hands.reach.instruments == std::vector<std::vector<TouchTarget>>{{at(1.0)}, {at(3.0)}} &&
                      mouth.reach.instruments == std::vector<std::vector<TouchTarget>>{{at(2.0)}},
                  "where each instrument stands: told to the part playing it, in its order");
    const std::vector<LimbSet> both{LimbSet{Limb::left_hand}, LimbSet{Limb::right_hand}};
    report.expect(hands.limbs.instruments == both &&
                      mouth.limbs.instruments == std::vector<LimbSet>{LimbSet{Limb::mouth}},
                  "the limbs each instrument is played with: told to the part playing it");

    player.update();
    player.let_go(99);
    report.expect(hands.updated == 1 && mouth.updated == 1 && hands.let_go_at == 99 && mouth.let_go_at == 99,
                  "each block's start and letting go: every part");

    hands.due = 200;
    mouth.due = 150;
    report.expect(player.next_due() == 150, "the graph waits for the first finger any part waits for");
    player.run_due(150);
    report.expect(mouth.ran == std::vector<std::int64_t>{150} && hands.ran.empty() && player.next_due() == 200,
                  "only what is due runs");

    hands.refusals = 2;
    mouth.refusals = 1;
    player.play(note(50), 5, 300); // no instrument of the stand
    report.expect(player.refused() == 4 && player.refused() == 0, "every part's refusals counted together, once");

    StandPerformer empty({}, {}, {});
    empty.play(note(62), std::nullopt, 0);
    report.expect(empty.refused() == 1 && !empty.next_due(), "a stand without instruments refuses every gesture");

    // two hand pans through the sessions' kinds: one part, playing both, in the stand's order
    HandpanVoice first, second;
    const InstrumentBody pan = handpan::HandPanBody{};
    const std::unique_ptr<StandPerformer> pans =
        SessionKinds::performer({2, 5}, {&pan, &pan}, {&first, &second}, PlayerHands{});
    report.expect(pans->instruments() == std::vector<std::size_t>{2, 5}, "two hand pans: one player, both instruments");

    return report.finish();
}
