// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// The hand pan's player (instruments/handpan/handpan_player.hpp) on a three-field instrument at 48 kHz: the ding in
// the middle, a field on each side; the weak hand at half the speed, so that each strike tells its hand (the strong
// one strikes 100, the weak one 68). Each side by its hand; the middle by the hand that did not play last, the strong
// one first (the left one for a left-handed player); a hand not ready gives the field to the other; a hand given is
// kept, or the gesture refused; a finger laid holds its hand until it lifts, a lift is always played; a note the
// instrument does not have is silent; a finger touches again after 1 / tap rate [H24], to the sample.
// Its expression (Anthony, 10/12/2026): a harmonic takes both hands (refused otherwise), its finger laid by the hand
// that does not strike, towards 'P' for the octave struck at 'O', towards 'O' for the fifth struck at 'P', sliding with
// the bend, lifted at rest; a muted note keeps the finger that struck, pressing as the wheel says; pressed after the
// strike, the finger waits for its hand; the expression reaches held keys only.
// Two hand pans (ticket 27), 0.7 m apart, one player: a note only one has goes to it; a note both have to the one a
// hand reaches sooner; a hand's arm takes the time Fitts' law gives [F54] [MK92] from one field to another, on one hand
// pan or across two, to the sample; a key let go lifts its note where it is held.
// Its stand (ticket 33): a hand pan played with the left hand alone (a shaker in the right) has every field struck by
// it, a gesture asking for the right hand refused, a harmonic too; the other hand pan keeps both hands.
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <string>
#include <utility>
#include <vector>

#include "constants/finger.hpp"
#include "constants/reach.hpp"
#include "instruments/handpan/field_shapes.hpp"
#include "instruments/handpan/handpan_player.hpp"
#include "models/gesture.hpp"
#include "models/handpan/sound_model.hpp"
#include "models/limb.hpp"
#include "models/limb_set.hpp"
#include "models/player_hands.hpp"
#include "models/player_reach.hpp"
#include "models/touch_target.hpp"
#include "modules/exciters/finger/resting_finger.hpp"
#include "support/test_report.hpp"

using namespace grms;

namespace
{
constexpr double RATE = 48000.0;
constexpr int DING = 50, LEFT_FIELD = 57, RIGHT_FIELD = 60, ABSENT = 99;
constexpr int STRONG = 100, WEAK = 68; // velocity 100 struck by each hand, the weak one at half the speed
constexpr double CLOSE = 1e-12;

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

// what the player asks of the engine, in order
struct Touch
{
    std::size_t pan;
    TouchKind kind;
    int note;
    int velocity;
    TouchPoint point;
    double force;
    std::optional<Hand> hand; // the hand that struck, or whose finger lies
};

// the hand pans as the player reaches them, what it asks of them recorded
struct RecordingEngine
{
    explicit RecordingEngine(std::vector<const handpan::SoundModel*> pans) : models(std::move(pans)) {}

    std::vector<const handpan::SoundModel*> models;
    std::vector<Touch> touches;

    std::size_t count() const { return models.size(); }
    const handpan::SoundModel* sound(std::size_t pan) const { return pan < models.size() ? models[pan] : nullptr; }
    void strike(std::size_t pan, int note, int velocity, TouchPoint point, Hand hand)
    {
        touches.push_back({pan, TouchKind::strike, note, velocity, point, 0.0, hand});
    }
    void lay(std::size_t pan, int note, TouchPoint point, double force, Hand hand)
    {
        touches.push_back({pan, TouchKind::rest, note, 0, point, force, hand});
    }
    void lift(std::size_t pan, int note) { touches.push_back({pan, TouchKind::lift, note, 0, {}, 0.0, {}}); }

    // the velocity of the last strike (0 if none), forgetting what was recorded
    int struck()
    {
        int velocity = 0;
        for (const Touch& t : touches)
            if (t.kind == TouchKind::strike)
                velocity = t.velocity;
        touches.clear();
        return velocity;
    }

    // the last finger laid, if any
    const Touch* laid() const
    {
        const Touch* last = nullptr;
        for (const Touch& t : touches)
            if (t.kind == TouchKind::rest)
                last = &t;
        return last;
    }

    bool lifted(int note) const
    {
        for (const Touch& t : touches)
            if (t.kind == TouchKind::lift && t.note == note)
                return true;
        return false;
    }
};

// a second hand pan: its own ding, the left field's note shared with the first, its own right field
constexpr int SECOND_DING = 62, SECOND_RIGHT = 65;
constexpr double FIELD_WIDTH = 0.1;   // m
constexpr double SIDE = 0.25;         // m from a ding to its side fields
constexpr double APART = 0.7;         // m between the two dings, the second on the first's right

handpan::SoundModel second_pan()
{
    handpan::SoundModel sound = three_fields();
    sound.fields[0].note = SECOND_DING;
    sound.fields[2].note = SECOND_RIGHT;
    return sound;
}

// the two hand pans' fields in the room: each ding, its left field, its right field (y to the left)
PlayerReach two_pans()
{
    auto pan = [](double y) {
        return std::vector<TouchTarget>{{{0.0, y, 0.0}, FIELD_WIDTH},
                                        {{0.0, y + SIDE, 0.0}, FIELD_WIDTH},
                                        {{0.0, y - SIDE, 0.0}, FIELD_WIDTH}};
    };
    return {{pan(0.0), pan(-APART)}};
}

// the samples Fitts' law gives a hand over `distance` to a field
std::int64_t travel(double distance)
{
    return static_cast<std::int64_t>(
        std::ceil((reach::FITTS_INTERCEPT + reach::FITTS_SLOPE * std::log2(2.0 * distance / FIELD_WIDTH)) * RATE));
}

// the hand pan the last strike went to
std::size_t pan_struck(const RecordingEngine& engine)
{
    std::size_t pan = 99;
    for (const Touch& t : engine.touches)
        if (t.kind == TouchKind::strike)
            pan = t.pan;
    return pan;
}

Gesture anywhere(Gesture gesture)
{
    gesture.instrument = ANY_INSTRUMENT;
    return gesture;
}

bool same(TouchPoint a, TouchPoint b) { return std::fabs(a.x - b.x) < CLOSE && std::fabs(a.y - b.y) < CLOSE; }

Gesture strike(int note, HandChoice hand = HandChoice::automatic)
{
    return {0, 0, note, 100, TouchKind::strike, {}, hand};
}

// a key held down, with the wheels where they are
Gesture key(int note, double bend, double press)
{
    return {0, 0, note, 100, TouchKind::strike, {}, HandChoice::automatic, bend, press, true};
}

Gesture wheels(double bend, double press)
{
    return {0, 0, 0, 0, TouchKind::move, {}, HandChoice::automatic, bend, press};
}

Gesture lift(int note) { return {0, 0, note, 0, TouchKind::lift}; }

// the velocity `hands` strike `gesture` with at `now` (0: refused)
int hit(handpan::HandpanPlayer& hands, const Gesture& gesture, const PlayerHands& player, std::int64_t now)
{
    static const handpan::SoundModel sound = three_fields();
    RecordingEngine engine{{&sound}};
    return hands.play(gesture, 0, engine, player, nullptr, now) ? engine.struck() : 0;
}
} // namespace

int main()
{
    test::TestReport report("handpan_player");
    const handpan::SoundModel sound = three_fields();
    const PlayerHands player{Handedness::right_handed, 0.5};
    const std::int64_t recovery = handpan::HandpanPlayer::recovery_samples(RATE, finger::TAP_RATE.value);
    report.expect(recovery == 7620, "a finger touches again after 1 / 6.3 Hz: 7620 samples at 48 kHz");

    {
        handpan::HandpanPlayer hands;
        report.expect(hit(hands, strike(LEFT_FIELD), player, 0) == WEAK &&
                          hit(hands, strike(RIGHT_FIELD), player, 0) == STRONG,
                      "each side by its hand, both at once");
    }
    {
        handpan::HandpanPlayer hands;
        report.expect(hit(hands, strike(DING), player, 0) == STRONG &&
                          hit(hands, strike(DING), player, recovery) == WEAK &&
                          hit(hands, strike(DING), player, 2 * recovery) == STRONG,
                      "the middle by the hand that did not play last, the strong one first");
    }
    {
        handpan::HandpanPlayer hands;
        const PlayerHands left_handed{Handedness::left_handed, 0.5};
        report.expect(hit(hands, strike(DING), left_handed, 0) == STRONG &&
                          hit(hands, strike(LEFT_FIELD), left_handed, 1) == WEAK,
                      "a left-handed player leads with the left hand (the right one then takes the left field)");
    }
    {
        handpan::HandpanPlayer hands;
        report.expect(hit(hands, strike(RIGHT_FIELD), player, 0) == STRONG &&
                          hit(hands, strike(RIGHT_FIELD), player, 1) == WEAK &&
                          hit(hands, strike(RIGHT_FIELD), player, 2) == 0 &&
                          hit(hands, strike(DING), player, recovery - 1) == 0 &&
                          hit(hands, strike(RIGHT_FIELD), player, recovery) == STRONG,
                      "a hand not ready gives the field to the other; neither ready: refused until 1 / rate");
    }
    {
        handpan::HandpanPlayer hands;
        report.expect(hit(hands, strike(RIGHT_FIELD, HandChoice::left), player, 0) == WEAK &&
                          hit(hands, strike(LEFT_FIELD, HandChoice::left), player, 1) == 0 &&
                          hit(hands, strike(LEFT_FIELD), player, 1) == STRONG,
                      "a hand given is kept (or the gesture refused), the other then free");
    }
    {
        handpan::HandpanPlayer hands;
        RecordingEngine engine{{&sound}};
        const bool laid = hands.play({0, 0, LEFT_FIELD, 0, TouchKind::rest}, 0, engine, player, nullptr, 0) &&
                          engine.laid() != nullptr && engine.laid()->force == finger::REST_FORCE;
        const bool held = hit(hands, strike(LEFT_FIELD), player, 10 * recovery) == STRONG &&
                          hit(hands, strike(LEFT_FIELD), player, 10 * recovery + 1) == 0;
        RecordingEngine lifting{{&sound}};
        const bool lifted = hands.play(lift(LEFT_FIELD), 0, lifting, player, nullptr, 10 * recovery + 2) &&
                            lifting.lifted(LEFT_FIELD) && hit(hands, strike(LEFT_FIELD), player, 12 * recovery) == WEAK;
        report.expect(laid && held && lifted, "a finger laid (lightly) holds its hand until it lifts");
        RecordingEngine absent{{&sound}};
        report.expect(hands.play(strike(ABSENT), 0, absent, player, nullptr, 13 * recovery) && absent.touches.empty(),
                      "a note the instrument does not have is silent");
    }
    report.expect(handpan::HandpanPlayer::hand_velocity(10, Hand::left, player) == 1,
                  "the weak hand at half the speed: 32 velocities lower, never below 1");

    // ---- the expression
    report.expect(RestingFinger::force(0.0) == finger::FORCE_MIN &&
                      std::fabs(RestingFinger::force(1.0) - finger::FORCE_MAX) < CLOSE &&
                      std::fabs(RestingFinger::force(0.5) - std::sqrt(finger::FORCE_MIN *
                                                                               finger::FORCE_MAX)) < CLOSE,
                  "a press from the lightest to the hardest force [HH97], in equal ratios");
    {
        handpan::HandpanPlayer hands;
        RecordingEngine engine{{&sound}};
        const bool played = hands.play(key(DING, -1.0, 0.0), 0, engine, player, nullptr, 0);
        const Touch* finger = engine.laid();
        report.expect(played && finger != nullptr &&
                          same(finger->point, handpan::FieldShapes::fifth_antinode()) &&
                          finger->force == finger::REST_FORCE && engine.struck() == STRONG,
                      "the octave: a finger laid lightly on 'P', the strong hand strikes");
        report.expect(hit(hands, strike(RIGHT_FIELD), player, 1) == 0 &&
                          hit(hands, strike(RIGHT_FIELD), player, recovery) == STRONG &&
                          hit(hands, strike(LEFT_FIELD), player, recovery + 1) == 0,
                      "a harmonic takes both hands: the finger holds its own until it lifts");
    }
    {
        handpan::HandpanPlayer hands;
        RecordingEngine engine{{&sound}};
        hands.play(key(DING, -1.0, 0.0), 0, engine, player, nullptr, 0);
        const bool struck_at_o = !engine.touches.empty() && engine.touches.back().kind == TouchKind::strike &&
                                 same(engine.touches.back().point, handpan::FieldShapes::octave_antinode());
        RecordingEngine sliding{{&sound}};
        hands.play(wheels(-0.5, 0.0), 0, sliding, player, nullptr, 100);
        const TouchPoint halfway{0.0, 0.5 * handpan::FieldShapes::fifth_antinode().y};
        const bool slid = sliding.laid() != nullptr && same(sliding.laid()->point, halfway);
        RecordingEngine resting{{&sound}};
        hands.play(wheels(0.0, 0.0), 0, resting, player, nullptr, 200);
        report.expect(struck_at_o && slid && resting.lifted(DING) &&
                          hit(hands, strike(LEFT_FIELD), player, recovery) == WEAK,
                      "struck at 'O'; the finger slides with the bend, lifts at rest, its hand free again");
    }
    {
        handpan::HandpanPlayer hands;
        RecordingEngine engine{{&sound}};
        hands.play(key(DING, 1.0, 0.0), 0, engine, player, nullptr, 0);
        report.expect(engine.laid() != nullptr &&
                          same(engine.laid()->point, handpan::FieldShapes::octave_antinode()) &&
                          same(engine.touches.back().point, handpan::FieldShapes::fifth_antinode()),
                      "the fifth: the finger on 'O', the strike at 'P'");
    }
    {
        handpan::HandpanPlayer hands;
        report.expect(hit(hands, strike(RIGHT_FIELD), player, 0) == STRONG &&
                          hit(hands, key(DING, -1.0, 0.0), player, 1) == 0 &&
                          hit(hands, key(DING, -1.0, 0.0), player, recovery) == WEAK,
                      "a harmonic with one hand not ready is refused; both ready, it is played");
    }
    {
        handpan::HandpanPlayer hands;
        RecordingEngine engine{{&sound}};
        hands.play(key(RIGHT_FIELD, 0.0, 1.0), 0, engine, player, nullptr, 0);
        const bool muted = engine.laid() != nullptr && engine.laid()->point == TouchPoint{} &&
                           std::fabs(engine.laid()->force - finger::FORCE_MAX) < CLOSE && engine.struck() == STRONG;
        const bool held = hit(hands, strike(RIGHT_FIELD), player, 5 * recovery) == WEAK;
        RecordingEngine lifting{{&sound}};
        hands.play(lift(RIGHT_FIELD), 0, lifting, player, nullptr, 5 * recovery + 1);
        report.expect(muted && held && lifting.lifted(RIGHT_FIELD) &&
                          hit(hands, strike(RIGHT_FIELD), player, 6 * recovery) == STRONG,
                      "muted: the finger that struck stays, pressing hard, its hand held until the key is let go");
    }
    {
        handpan::HandpanPlayer hands;
        RecordingEngine engine{{&sound}};
        hands.play(key(RIGHT_FIELD, 0.0, 0.0), 0, engine, player, nullptr, 0);
        RecordingEngine early{{&sound}};
        hands.play(wheels(0.0, 0.5), 0, early, player, nullptr, 10);
        const bool waits = early.touches.empty() && hands.next_due() == recovery;
        RecordingEngine before{{&sound}}, due{{&sound}};
        hands.run_due(before, player, nullptr, recovery - 1);
        hands.run_due(due, player, nullptr, recovery);
        report.expect(waits && before.touches.empty() && due.laid() != nullptr &&
                          std::fabs(due.laid()->force - RestingFinger::force(0.5)) < CLOSE &&
                          !hands.next_due(),
                      "pressed after the strike: the finger that struck is laid once its hand is ready, to the sample");
    }
    {
        handpan::HandpanPlayer hands;
        RecordingEngine engine{{&sound}};
        hands.play(strike(RIGHT_FIELD), 0, engine, player, nullptr, 0);
        RecordingEngine moved{{&sound}};
        hands.play(wheels(-1.0, 1.0), 0, moved, player, nullptr, 10 * recovery);
        report.expect(moved.touches.empty() && !hands.next_due(),
                      "the wheels reach held keys only (a click is not muted later)");
    }

    // ---- two hand pans, one player
    const handpan::SoundModel second = second_pan();
    const PlayerReach reach = two_pans();
    {
        handpan::HandpanPlayer hands;
        RecordingEngine both{{&sound, &second}};
        report.expect(hands.play(anywhere(strike(SECOND_DING)), std::nullopt, both, player, &reach, 0) &&
                          pan_struck(both) == 1,
                      "a note only the second hand pan has goes to it");
    }
    {
        handpan::HandpanPlayer hands;
        RecordingEngine both{{&sound, &second}};
        hands.play(strike(LEFT_FIELD), 1, both, player, &reach, 0);
        RecordingEngine near{{&sound, &second}};
        const bool second_near = hands.play(anywhere(strike(LEFT_FIELD)), std::nullopt, near, player, &reach,
                                            10 * recovery) &&
                                 pan_struck(near) == 1;
        hands.play(strike(LEFT_FIELD), 0, both, player, &reach, 20 * recovery);
        RecordingEngine back{{&sound, &second}};
        const bool first_near = hands.play(anywhere(strike(LEFT_FIELD)), std::nullopt, back, player, &reach,
                                           30 * recovery) &&
                                pan_struck(back) == 0;
        report.expect(second_near && first_near, "a note both have goes where the hand already is");
    }
    {
        handpan::HandpanPlayer hands;
        const std::int64_t across = travel(std::hypot(APART, 0.0));
        RecordingEngine both{{&sound, &second}};
        hands.play(strike(LEFT_FIELD, HandChoice::left), 0, both, player, &reach, 0);
        RecordingEngine early{{&sound, &second}}, late{{&sound, &second}};
        const bool waits =
            across > recovery &&
            !hands.play(strike(LEFT_FIELD, HandChoice::left), 1, early, player, &reach, across - 1) &&
            hands.play(strike(LEFT_FIELD, HandChoice::left), 1, late, player, &reach, across) && pan_struck(late) == 1;
        report.expect(waits, "from one hand pan to the other, 0.7 m: the arm's travel, " + std::to_string(across) +
                                 " samples (Fitts), not the finger's " + std::to_string(recovery));
    }
    {
        handpan::HandpanPlayer hands;
        const std::int64_t to_ding = travel(SIDE);
        RecordingEngine pan{{&sound, &second}};
        hands.play(strike(LEFT_FIELD, HandChoice::left), 0, pan, player, &reach, 0);
        const bool waits = to_ding > recovery &&
                           !hands.play(strike(DING, HandChoice::left), 0, pan, player, &reach, to_ding - 1) &&
                           hands.play(strike(DING, HandChoice::left), 0, pan, player, &reach, to_ding);
        report.expect(waits, "on one hand pan, a side field to the ding: " + std::to_string(to_ding) + " samples");
    }
    {
        handpan::HandpanPlayer hands;
        RecordingEngine both{{&sound, &second}};
        hands.play(anywhere(key(SECOND_RIGHT, 0.0, 1.0)), std::nullopt, both, player, &reach, 0);
        RecordingEngine lifting{{&sound, &second}};
        hands.play(anywhere(lift(SECOND_RIGHT)), std::nullopt, lifting, player, &reach, 10);
        report.expect(lifting.touches.size() == 1 && lifting.touches[0].pan == 1 && lifting.lifted(SECOND_RIGHT),
                      "a key let go lifts its note on the hand pan that holds it");
    }
    {
        handpan::HandpanPlayer hands;
        hands.set_limbs(0, {Limb::left_hand});
        report.expect(hit(hands, strike(RIGHT_FIELD), player, 0) == WEAK &&
                          hit(hands, strike(DING), player, recovery) == WEAK &&
                          hit(hands, strike(LEFT_FIELD, HandChoice::right), player, 2 * recovery) == 0 &&
                          hit(hands, key(DING, 0.5, 0.0), player, 3 * recovery) == 0,
                      "the right hand held elsewhere: every field struck by the left, the right asked for or a harmonic "
                      "refused");
        RecordingEngine both{{&sound, &second}};
        report.expect(hands.play(strike(SECOND_RIGHT), 1, both, player, nullptr, 4 * recovery) && both.struck() == STRONG,
                      "the other hand pan of the stand still played with both hands");
    }
    return report.finish();
}
