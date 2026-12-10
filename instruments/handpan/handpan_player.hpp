// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// The hand pan's player on the audio thread: every gesture played live (a key, a click, MIDI) or by a part goes
// through their two hands, one striking finger each (Anthony, 10/12/2026). The rules of GRM Hand Pan
// (core/hand_assignment.hpp): a gesture given a hand keeps it; a field on a side is struck by that side's hand; a
// field in the middle by the hand that did not play last (the strong hand leads). A finger needs its time before it
// strikes again (constants/finger.hpp): when the hand a field calls for is not ready, the other one takes the field
// (a player has two fingers); when neither is, the gesture is not played. Laying a finger takes a hand like a strike;
// lifting one is always played. The weaker hand strikes slower: a MIDI velocity is a fingertip speed.
#pragma once

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <optional>

#include "constants/finger.hpp"
#include "constants/handpan/sound.hpp"
#include "constants/midi.hpp"
#include "models/gesture.hpp"
#include "models/handpan/sound_model.hpp"
#include "models/player_hands.hpp"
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

    // the gesture as the player plays it at sample `now` on `sound` (its velocity struck by the hand that plays it),
    // or nothing when no hand can play it. A note the instrument has no field for passes untouched (it is silent).
    std::optional<Gesture> play(const Gesture& gesture, const SoundModel& sound, const PlayerHands& player,
                                std::int64_t now)
    {
        const int field = sound.field_of(gesture.note);
        if (gesture.kind == TouchKind::lift || field < 0)
            return gesture;

        const std::optional<Hand> chosen = TwoHands::chosen(gesture.hand);
        const Hand first = chosen ? *chosen : called(sound.fields[static_cast<std::size_t>(field)].position, player);
        const std::int64_t recovery = recovery_samples(sound.sample_rate, player.tap_rate);
        std::optional<Hand> hand;
        if (hands_.ready(first, now, recovery))
            hand = first;
        else if (!chosen && hands_.ready(TwoHands::other(first), now, recovery))
            hand = TwoHands::other(first);
        if (!hand)
            return std::nullopt;

        hands_.touch(*hand, now);
        Gesture played = gesture;
        played.hand = *hand == Hand::left ? HandChoice::left : HandChoice::right;
        if (played.kind == TouchKind::strike)
            played.velocity = hand_velocity(played.velocity, *hand, player);
        return played;
    }

private:
    // the samples a finger needs between two strikes (none if no rate is set)
    static std::int64_t recovery_samples(double sample_rate, double tap_rate)
    {
        return tap_rate > 0.0 ? static_cast<std::int64_t>(std::ceil(sample_rate / tap_rate)) : 0;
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
};
} // namespace grms::handpan
