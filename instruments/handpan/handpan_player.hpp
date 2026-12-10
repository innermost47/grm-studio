// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// The hand pan's player on the audio thread: every gesture played live (a key, a click, MIDI) or by a part goes
// through their two hands, one striking finger each (Anthony, 10/12/2026). The rules of GRM Hand Pan
// (core/hand_assignment.hpp): a gesture given a hand keeps it; a field on a side is struck by that side's hand; a
// field in the middle by the hand that did not play last (the strong hand leads). A finger needs its time before it
// touches again (constants/finger.hpp): when the hand a field calls for is not ready, the other one takes the field
// (a player has two fingers); when neither is, the gesture is not played. A finger laid holds its hand until it lifts;
// lifting is always played. The weaker hand strikes slower: a MIDI velocity is a fingertip speed.
//
// Its expression (Anthony, 10/12/2026), each costing a finger:
// - the bend, a harmonic: the other hand lays a finger on the field and the hand that strikes it strikes the antinode
//   of the mode kept. Down the octave (the finger towards 'P', the strike at 'O'), up the compound fifth (the finger
//   towards 'O', the strike at 'P'), as GRM Hand Pan's harmonics; the finger lies as far from the apex 'D' as the bend
//   goes and slides with it while the note rings: the modes are damped by their shapes under it, imperfections
//   included. Back at rest, the finger lifts. Both hands ready, or the strike is refused.
// - the press, a muted note: the finger that struck stays and presses (RestingFinger::force); pressed after the
//   strike, the hand lays it again once it is ready (striking then laying takes the time of a touch).
// The expression reaches a note while its key is held (Gesture::held): the fingers follow the wheels to the sample.
#pragma once

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <optional>

#include "constants/finger.hpp"
#include "constants/handpan/sound.hpp"
#include "constants/midi.hpp"
#include "instruments/handpan/field_shapes.hpp"
#include "models/gesture.hpp"
#include "models/handpan/sound_model.hpp"
#include "models/player_hands.hpp"
#include "modules/exciters/finger/resting_finger.hpp"
#include "modules/players/two_hands.hpp"

namespace grms::handpan
{
class HandpanPlayer
{
public:
    // the velocity struck by `hand` (GRM Hand Pan's PatternCompiler::hand_velocity): the weak hand's fingertip is
    // slower, an octave of speed every finger::MIDI_VELOCITY_STEPS_PER_DOUBLING steps
    static int hand_velocity(int velocity, Hand hand, const PlayerHands& player)
    {
        if (hand == TwoHands::strong(player.handedness) || player.weak_hand_speed <= 0.0)
            return velocity;
        const double shift = finger::MIDI_VELOCITY_STEPS_PER_DOUBLING * std::log2(player.weak_hand_speed);
        return std::clamp(velocity + static_cast<int>(std::lround(shift)), 1, midi::VELOCITIES - 1);
    }

    // where a harmonic's finger lies for a bend (not 0): from the apex towards the antinode of the mode it damps
    static TouchPoint harmonic_finger(double bend)
    {
        const double reach = std::min(std::fabs(bend), 1.0);
        const TouchPoint antinode = bend < 0.0 ? FieldShapes::fifth_antinode() : FieldShapes::octave_antinode();
        return {reach * antinode.x, reach * antinode.y};
    }

    // where a harmonic is struck: the antinode of the mode it keeps
    static TouchPoint harmonic_strike(double bend)
    {
        return bend < 0.0 ? FieldShapes::octave_antinode() : FieldShapes::fifth_antinode();
    }

    // the samples a finger needs between two touches (none if no rate is set)
    static std::int64_t recovery_samples(double sample_rate, double tap_rate)
    {
        return tap_rate > 0.0 ? static_cast<std::int64_t>(std::ceil(sample_rate / tap_rate)) : 0;
    }

    // plays `gesture` at sample `now` on `sound` into `engine` (strike, lay, lift: HandpanEngine's), as the player's
    // hands can; false when they cannot (nothing is then played). A note the instrument has no field for is silent.
    template <class Engine>
    bool play(const Gesture& gesture, const SoundModel& sound, const PlayerHands& player, std::int64_t now,
              Engine& engine)
    {
        if (gesture.kind == TouchKind::move)
        {
            bend_ = gesture.bend;
            press_ = gesture.press;
            for (int f = 0; f < sound.field_count; ++f)
                follow(f, sound, player, now, engine);
            return true;
        }
        const int field = sound.field_of(gesture.note);
        if (field < 0)
            return true;
        if (gesture.kind == TouchKind::lift)
        {
            fields_[static_cast<std::size_t>(field)].held = false;
            lift(field, sound, engine);
            return true;
        }
        return gesture.kind == TouchKind::rest ? rest(gesture, field, sound, player, now, engine)
                                               : strike(gesture, field, sound, player, now, engine);
    }

    // the next sample a finger waits for (a muted note's or a harmonic's, once its hand is ready), if one waits
    std::optional<std::int64_t> next_due() const
    {
        std::optional<std::int64_t> next;
        for (const FieldState& state : fields_)
            if (state.due && (!next || *state.due < *next))
                next = state.due;
        return next;
    }

    // the fingers due by sample `now` follow the expression
    template <class Engine>
    void run_due(const SoundModel& sound, const PlayerHands& player, std::int64_t now, Engine& engine)
    {
        for (int f = 0; f < sound.field_count; ++f)
        {
            FieldState& state = fields_[static_cast<std::size_t>(f)];
            if (state.due && *state.due <= now)
            {
                state.due.reset();
                follow(f, sound, player, now, engine);
            }
        }
    }

private:
    // a field as the player knows it: its key held, the hand and the place that struck it last, the finger on it
    struct FieldState
    {
        bool held = false;
        Hand struck_by = Hand::right;
        TouchPoint struck{};
        std::optional<Hand> finger;
        std::optional<std::int64_t> due; // a finger waits for its hand until then
    };

    // the hand that plays a gesture on `field` (both ready for a harmonic, the first one striking), if one can
    std::optional<Hand> take(HandChoice choice, int field, bool both, const SoundModel& sound,
                             const PlayerHands& player, std::int64_t now) const
    {
        const std::optional<Hand> chosen = TwoHands::chosen(choice);
        const Hand first = chosen ? *chosen : called(sound.fields[static_cast<std::size_t>(field)].position, player);
        const std::int64_t recovery = recovery_samples(sound.sample_rate, player.tap_rate);
        const bool first_ready = hands_.ready(first, now, recovery);
        const bool other_ready = hands_.ready(TwoHands::other(first), now, recovery);
        if (both)
            return first_ready && other_ready ? std::optional<Hand>(first) : std::nullopt;
        if (first_ready)
            return first;
        if (!chosen && other_ready)
            return TwoHands::other(first);
        return std::nullopt;
    }

    template <class Engine>
    bool strike(const Gesture& gesture, int field, const SoundModel& sound, const PlayerHands& player,
                std::int64_t now, Engine& engine)
    {
        const bool harmonic = gesture.bend != 0.0;
        const std::optional<Hand> hand = take(gesture.hand, field, harmonic, sound, player, now);
        if (!hand)
            return false;
        if (harmonic || gesture.press > 0.0)
            lift(field, sound, engine); // a finger left on the field makes way for this one
        const TouchPoint point = harmonic ? harmonic_strike(gesture.bend) : gesture.point;
        FieldState& state = fields_[static_cast<std::size_t>(field)];
        state.held = gesture.held;
        state.struck_by = *hand;
        state.struck = point;
        hands_.touch(*hand, now);
        if (harmonic)
        {
            hands_.touch(TwoHands::other(*hand), now);
            lay(field, TwoHands::other(*hand), harmonic_finger(gesture.bend), gesture.press, sound, engine);
        }
        else if (gesture.press > 0.0)
            lay(field, *hand, point, gesture.press, sound, engine);
        engine.strike(gesture.note, hand_velocity(gesture.velocity, *hand, player), point);
        return true;
    }

    template <class Engine>
    bool rest(const Gesture& gesture, int field, const SoundModel& sound, const PlayerHands& player,
              std::int64_t now, Engine& engine)
    {
        const std::optional<Hand> hand = take(gesture.hand, field, false, sound, player, now);
        if (!hand)
            return false;
        lift(field, sound, engine);
        hands_.touch(*hand, now);
        lay(field, *hand, gesture.point, gesture.press, sound, engine);
        return true;
    }

    // the finger of a held field where the expression wants it: none, a harmonic's (the hand that did not strike), a
    // muted note's (the hand that struck, where it struck); a finger there slides, a hand not ready yet is waited for
    template <class Engine>
    void follow(int field, const SoundModel& sound, const PlayerHands& player, std::int64_t now, Engine& engine)
    {
        FieldState& state = fields_[static_cast<std::size_t>(field)];
        if (!state.held)
            return;
        const bool harmonic = bend_ != 0.0;
        if (!harmonic && press_ <= 0.0)
        {
            lift(field, sound, engine);
            return;
        }
        const TouchPoint point = harmonic ? harmonic_finger(bend_) : state.struck;
        if (state.finger)
        {
            engine.lay(sound.fields[static_cast<std::size_t>(field)].note, point, RestingFinger::force(press_));
            return;
        }
        const Hand hand = harmonic ? TwoHands::other(state.struck_by) : state.struck_by;
        if (hands_.holding(hand))
            return;
        const std::int64_t recovery = recovery_samples(sound.sample_rate, player.tap_rate);
        if (!hands_.ready(hand, now, recovery))
        {
            state.due = hands_.ready_at(hand, recovery);
            return;
        }
        hands_.touch(hand, now);
        lay(field, hand, point, press_, sound, engine);
    }

    template <class Engine>
    void lay(int field, Hand hand, TouchPoint point, double press, const SoundModel& sound, Engine& engine)
    {
        FieldState& state = fields_[static_cast<std::size_t>(field)];
        hands_.hold(hand);
        state.finger = hand;
        state.due.reset();
        engine.lay(sound.fields[static_cast<std::size_t>(field)].note, point, RestingFinger::force(press));
    }

    // the finger on `field` lifts (if one lies there, or waits for its hand)
    template <class Engine>
    void lift(int field, const SoundModel& sound, Engine& engine)
    {
        FieldState& state = fields_[static_cast<std::size_t>(field)];
        state.due.reset();
        if (state.finger)
            hands_.release(*state.finger);
        state.finger.reset();
        engine.lift(sound.fields[static_cast<std::size_t>(field)].note);
    }

    // the hand a field calls for: its side's, or in the middle the one that did not play last
    Hand called(double position, const PlayerHands& player) const
    {
        if (std::fabs(position) > CENTRE_POSITION_TOLERANCE)
            return position > 0.0 ? Hand::right : Hand::left;
        const std::optional<Hand> last = hands_.last();
        return last ? TwoHands::other(*last) : TwoHands::strong(player.handedness);
    }

    TwoHands hands_;
    std::array<FieldState, static_cast<std::size_t>(MAX_FIELDS)> fields_{};
    double bend_ = 0.0, press_ = 0.0; // the expression the held notes follow
};
} // namespace grms::handpan
