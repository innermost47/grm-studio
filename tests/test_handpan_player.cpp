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
#include <cmath>
#include <cstdint>
#include <vector>

#include "constants/finger.hpp"
#include "instruments/handpan/field_shapes.hpp"
#include "instruments/handpan/handpan_player.hpp"
#include "models/gesture.hpp"
#include "models/handpan/sound_model.hpp"
#include "models/player_hands.hpp"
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
    TouchKind kind;
    int note;
    int velocity;
    TouchPoint point;
    double force;
};

struct RecordingEngine
{
    std::vector<Touch> touches;

    void strike(int note, int velocity, TouchPoint point)
    {
        touches.push_back({TouchKind::strike, note, velocity, point, 0.0});
    }
    void lay(int note, TouchPoint point, double force) { touches.push_back({TouchKind::rest, note, 0, point, force}); }
    void lift(int note) { touches.push_back({TouchKind::lift, note, 0, {}, 0.0}); }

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
    RecordingEngine engine;
    return hands.play(gesture, sound, player, now, engine) ? engine.struck() : 0;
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
        RecordingEngine engine;
        const bool laid = hands.play({0, 0, LEFT_FIELD, 0, TouchKind::rest}, sound, player, 0, engine) &&
                          engine.laid() != nullptr && engine.laid()->force == finger::REST_FORCE;
        const bool held = hit(hands, strike(LEFT_FIELD), player, 10 * recovery) == STRONG &&
                          hit(hands, strike(LEFT_FIELD), player, 10 * recovery + 1) == 0;
        RecordingEngine lifting;
        const bool lifted = hands.play(lift(LEFT_FIELD), sound, player, 10 * recovery + 2, lifting) &&
                            lifting.lifted(LEFT_FIELD) && hit(hands, strike(LEFT_FIELD), player, 12 * recovery) == WEAK;
        report.expect(laid && held && lifted, "a finger laid (lightly) holds its hand until it lifts");
        RecordingEngine absent;
        report.expect(hands.play(strike(ABSENT), sound, player, 13 * recovery, absent) && absent.touches.empty(),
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
        RecordingEngine engine;
        const bool played = hands.play(key(DING, -1.0, 0.0), sound, player, 0, engine);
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
        RecordingEngine engine;
        hands.play(key(DING, -1.0, 0.0), sound, player, 0, engine);
        const bool struck_at_o = !engine.touches.empty() && engine.touches.back().kind == TouchKind::strike &&
                                 same(engine.touches.back().point, handpan::FieldShapes::octave_antinode());
        RecordingEngine sliding;
        hands.play(wheels(-0.5, 0.0), sound, player, 100, sliding);
        const TouchPoint halfway{0.0, 0.5 * handpan::FieldShapes::fifth_antinode().y};
        const bool slid = sliding.laid() != nullptr && same(sliding.laid()->point, halfway);
        RecordingEngine resting;
        hands.play(wheels(0.0, 0.0), sound, player, 200, resting);
        report.expect(struck_at_o && slid && resting.lifted(DING) &&
                          hit(hands, strike(LEFT_FIELD), player, recovery) == WEAK,
                      "struck at 'O'; the finger slides with the bend, lifts at rest, its hand free again");
    }
    {
        handpan::HandpanPlayer hands;
        RecordingEngine engine;
        hands.play(key(DING, 1.0, 0.0), sound, player, 0, engine);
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
        RecordingEngine engine;
        hands.play(key(RIGHT_FIELD, 0.0, 1.0), sound, player, 0, engine);
        const bool muted = engine.laid() != nullptr && engine.laid()->point == TouchPoint{} &&
                           std::fabs(engine.laid()->force - finger::FORCE_MAX) < CLOSE && engine.struck() == STRONG;
        const bool held = hit(hands, strike(RIGHT_FIELD), player, 5 * recovery) == WEAK;
        RecordingEngine lifting;
        hands.play(lift(RIGHT_FIELD), sound, player, 5 * recovery + 1, lifting);
        report.expect(muted && held && lifting.lifted(RIGHT_FIELD) &&
                          hit(hands, strike(RIGHT_FIELD), player, 6 * recovery) == STRONG,
                      "muted: the finger that struck stays, pressing hard, its hand held until the key is let go");
    }
    {
        handpan::HandpanPlayer hands;
        RecordingEngine engine;
        hands.play(key(RIGHT_FIELD, 0.0, 0.0), sound, player, 0, engine);
        RecordingEngine early;
        hands.play(wheels(0.0, 0.5), sound, player, 10, early);
        const bool waits = early.touches.empty() && hands.next_due() == recovery;
        RecordingEngine before, due;
        hands.run_due(sound, player, recovery - 1, before);
        hands.run_due(sound, player, recovery, due);
        report.expect(waits && before.touches.empty() && due.laid() != nullptr &&
                          std::fabs(due.laid()->force - RestingFinger::force(0.5)) < CLOSE &&
                          !hands.next_due(),
                      "pressed after the strike: the finger that struck is laid once its hand is ready, to the sample");
    }
    {
        handpan::HandpanPlayer hands;
        RecordingEngine engine;
        hands.play(strike(RIGHT_FIELD), sound, player, 0, engine);
        RecordingEngine moved;
        hands.play(wheels(-1.0, 1.0), sound, player, 10 * recovery, moved);
        report.expect(moved.touches.empty() && !hands.next_due(),
                      "the wheels reach held keys only (a click is not muted later)");
    }
    return report.finish();
}
