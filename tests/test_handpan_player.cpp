// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// The hand pan's player (instruments/handpan/handpan_player.hpp) on a three-field instrument at 48 kHz: the ding in
// the middle, a field on each side. Each side by its hand; the middle by the hand that did not play last, the strong
// one first (the left one for a left-handed player); a hand not ready gives the field to the other; three strikes at
// once, two played; a hand given is kept, or the gesture refused; a finger laid takes a hand, a lifted one never;
// a note the instrument does not have passes; the weak hand strikes slower; a finger strikes again after
// 1 / tap rate [H24], to the sample.
#include <cmath>
#include <cstdint>
#include <optional>

#include "constants/finger.hpp"
#include "instruments/handpan/handpan_player.hpp"
#include "models/gesture.hpp"
#include "models/handpan/sound_model.hpp"
#include "models/player_hands.hpp"
#include "support/test_report.hpp"

using namespace grms;

namespace
{
constexpr double RATE = 48000.0;
constexpr int DING = 50, LEFT_FIELD = 57, RIGHT_FIELD = 60, ABSENT = 99;

handpan::SoundModel three_fields()
{
    handpan::SoundModel sound;
    sound.sample_rate = RATE;
    sound.field_count = 3;
    sound.fields[0].note = DING;
    sound.fields[1].note = LEFT_FIELD;
    sound.fields[1].position = -0.8;
    sound.fields[2].note = RIGHT_FIELD;
    sound.fields[2].position = 0.8;
    return sound;
}

// the hand that played a gesture, or none
std::optional<HandChoice> hand_of(const std::optional<Gesture>& played)
{
    return played ? std::optional<HandChoice>(played->hand) : std::nullopt;
}

Gesture strike(int note, HandChoice hand = HandChoice::automatic)
{
    return {0, 0, note, 100, TouchKind::strike, {}, hand};
}
} // namespace

int main()
{
    test::TestReport report("handpan_player");
    const handpan::SoundModel sound = three_fields();
    const PlayerHands player;
    const auto recovery = static_cast<std::int64_t>(std::ceil(RATE / finger::TAP_RATE.value));
    report.expect(recovery == 7620, "a finger strikes again after 1 / 6.3 Hz: 7620 samples at 48 kHz");

    {
        handpan::HandpanPlayer hands;
        report.expect(hand_of(hands.play(strike(LEFT_FIELD), sound, player, 0)) == HandChoice::left &&
                          hand_of(hands.play(strike(RIGHT_FIELD), sound, player, 0)) == HandChoice::right,
                      "each side by its hand, both at once");
    }
    {
        handpan::HandpanPlayer hands;
        const bool alternate = hand_of(hands.play(strike(DING), sound, player, 0)) == HandChoice::right &&
                               hand_of(hands.play(strike(DING), sound, player, recovery)) == HandChoice::left &&
                               hand_of(hands.play(strike(DING), sound, player, 2 * recovery)) == HandChoice::right;
        report.expect(alternate, "the middle by the hand that did not play last, the strong one first");
    }
    {
        handpan::HandpanPlayer hands;
        const PlayerHands left_handed{Handedness::left_handed};
        report.expect(hand_of(hands.play(strike(DING), sound, left_handed, 0)) == HandChoice::left,
                      "a left-handed player leads with the left hand");
    }
    {
        handpan::HandpanPlayer hands;
        const bool played = hand_of(hands.play(strike(RIGHT_FIELD), sound, player, 0)) == HandChoice::right &&
                            hand_of(hands.play(strike(RIGHT_FIELD), sound, player, 1)) == HandChoice::left &&
                            !hands.play(strike(RIGHT_FIELD), sound, player, 2) &&
                            !hands.play(strike(DING), sound, player, recovery - 1) &&
                            hand_of(hands.play(strike(RIGHT_FIELD), sound, player, recovery)) == HandChoice::right;
        report.expect(played, "a hand not ready gives the field to the other; neither ready: refused until 1 / rate");
    }
    {
        handpan::HandpanPlayer hands;
        report.expect(hand_of(hands.play(strike(RIGHT_FIELD, HandChoice::left), sound, player, 0)) ==
                              HandChoice::left &&
                          !hands.play(strike(LEFT_FIELD, HandChoice::left), sound, player, 1) &&
                          hand_of(hands.play(strike(LEFT_FIELD), sound, player, 1)) == HandChoice::right,
                      "a hand given is kept (or the gesture refused), the other then free");
    }
    {
        handpan::HandpanPlayer hands;
        const Gesture rest{0, 0, LEFT_FIELD, 0, TouchKind::rest};
        const Gesture lift{0, 0, LEFT_FIELD, 0, TouchKind::lift};
        const bool resting = hand_of(hands.play(rest, sound, player, 0)) == HandChoice::left &&
                             hands.play(lift, sound, player, 1).has_value() &&
                             hands.play(lift, sound, player, 2).has_value() &&
                             hand_of(hands.play(strike(LEFT_FIELD), sound, player, 3)) == HandChoice::right;
        report.expect(resting, "a finger laid takes a hand, a lifted one is always played");
        const std::optional<Gesture> absent = hands.play(strike(ABSENT), sound, player, 4);
        report.expect(absent && absent->hand == HandChoice::automatic, "a note the instrument does not have passes");
    }
    {
        handpan::HandpanPlayer hands;
        const PlayerHands slower{Handedness::right_handed, 0.5};
        const std::optional<Gesture> strong = hands.play(strike(RIGHT_FIELD), sound, slower, 0);
        const std::optional<Gesture> weak = hands.play(strike(LEFT_FIELD), sound, slower, 0);
        report.expect(strong && strong->velocity == 100 && weak && weak->velocity == 68 &&
                          handpan::HandpanPlayer::hand_velocity(10, Hand::left, slower) == 1,
                      "the weak hand at half the speed: 32 velocities lower, never below 1");
    }
    return report.finish();
}
