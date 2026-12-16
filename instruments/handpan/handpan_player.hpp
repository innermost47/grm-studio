// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// A hand pan player on the audio thread: every gesture played live (a key, a click, MIDI) or by a part goes through
// their two hands, one striking finger each (Anthony, 10/12/2026), on one hand pan or several set around them (ticket
// 27). The rules of GRM Hand Pan (core/hand_assignment.hpp): a gesture given a hand keeps it; a field on a side is
// struck by that side's hand; a field in the middle by the hand that did not play last (the strong hand leads). A hand
// touches again once its finger is ready (the tap rate [H24]) and its arm has carried it to the field aimed at (Fitts'
// law [F54], modules/players/hand_travel.hpp): when the hand a field calls for cannot, the other one takes the field;
// when neither can, the gesture is not played. A finger laid holds its hand until it lifts; lifting is always played.
// A hand pan is played only with the hands the player's stand leaves it (modules/players/stand_planner.hpp: a shaker
// held in the other hand): a gesture asking for another hand is refused, a harmonic needing both too.
// The weaker hand strikes slower: a MIDI velocity is a fingertip speed.
//
// A gesture for any of the player's hand pans (the keyboard's) goes to one that has its note, the one a hand reaches
// soonest (the first of them on a tie); a key let go lifts the note wherever it is held.
//
// Its expression (Anthony, 10/12/2026), each costing a finger:
// - the bend, a harmonic: the other hand lays a finger on the field and the hand that strikes it strikes the antinode
//   of the mode kept. Down the octave (the finger towards 'P', the strike at 'O'), up the compound fifth (the finger
//   towards 'O', the strike at 'P'), as GRM Hand Pan's harmonics; the finger lies as far from the apex 'D' as the bend
//   goes and slides with it while the note rings: the modes are damped by their shapes under it, imperfections
//   included. Back at rest, the finger lifts. Both hands ready, or the strike is refused.
// - the press, a muted note: the finger that struck stays and presses (RestingFinger::force); pressed after the
//   strike, the hand lays it again once it is ready.
// The expression reaches a note while its key is held (Gesture::held): the fingers follow the wheels to the sample.
//
// The hand pans are reached through `Pans` (session/players/handpan_performer.hpp, or a test's): count(), sound(pan)
// (null before its first model), strike(pan, note, velocity, point, hand), lay(pan, note, point, force, hand),
// lift(pan, note).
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
#include "models/limb_set.hpp"
#include "models/player_hands.hpp"
#include "models/player_reach.hpp"
#include "modules/exciters/finger/resting_finger.hpp"
#include "modules/players/hand_travel.hpp"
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

    // plays `gesture` at sample `now` on hand pan `pan` of `pans` (none: whichever has its note), as the player's
    // hands can, aiming at `reach` (where each field stands; none known: no travel); false when they cannot (nothing
    // is then played). A note no hand pan has is silent.
    template <class Pans>
    bool play(const Gesture& gesture, std::optional<std::size_t> pan, Pans& pans, const PlayerHands& player,
              const PlayerReach* reach, std::int64_t now)
    {
        const Context<Pans> at{pans, player, reach, now};
        taken_.reset();
        if (gesture.kind == TouchKind::move)
        {
            bend_ = gesture.bend;
            press_ = gesture.press;
            for_each_field(pans, [&](std::size_t p, int f) { follow(p, f, at); });
            return true;
        }
        if (gesture.kind == TouchKind::lift)
        {
            for (std::size_t p = 0; p < played(pans); ++p)
                if (!pan || *pan == p)
                    if (const int f = field_of(pans, p, gesture.note); f >= 0)
                    {
                        state(p, f).held = false;
                        lift(p, f, at);
                    }
            return true;
        }
        const bool harmonic = gesture.kind == TouchKind::strike && gesture.bend != 0.0;
        std::optional<Choice> chosen;
        for (std::size_t p = 0; p < played(pans); ++p)
        {
            if (pan && *pan != p)
                continue;
            const int f = field_of(pans, p, gesture.note);
            if (f < 0)
                continue;
            const std::optional<Choice> choice = take(gesture.hand, p, f, harmonic, at);
            if (choice && (!chosen || choice->travel < chosen->travel))
                chosen = choice;
        }
        if (!chosen)
            return pan ? field_of(pans, *pan, gesture.note) < 0 : !has_note(pans, gesture.note);
        taken_ = chosen->hand;
        if (gesture.kind == TouchKind::rest)
        {
            lift(chosen->pan, chosen->field, at);
            touch(chosen->hand, chosen->pan, chosen->field, at);
            lay(chosen->pan, chosen->field, chosen->hand, gesture.point, gesture.press, at);
            return true;
        }
        strike(gesture, *chosen, harmonic, at);
        return true;
    }

    // the hands hand pan `pan` is played with from now on (both until told)
    void set_limbs(std::size_t pan, LimbSet limbs)
    {
        if (pan < limbs_.size())
            limbs_[pan] = limbs;
    }

    // the hand that took the last strike or laid finger played (the one that strikes, for a harmonic), none when it
    // was refused or was another gesture
    std::optional<Hand> taken() const { return taken_; }

    // every finger laid or waited for lifted at sample `now`, every key let go
    template <class Pans>
    void let_go(Pans& pans, const PlayerHands& player, std::int64_t now)
    {
        const Context<Pans> at{pans, player, nullptr, now};
        for_each_field(pans, [&](std::size_t p, int f) {
            FieldState& s = state(p, f);
            s.held = false;
            if (s.finger || s.due)
                lift(p, f, at);
        });
    }

    // the next sample a finger waits for (a muted note's or a harmonic's, once its hand is ready), if one waits
    std::optional<std::int64_t> next_due() const
    {
        std::optional<std::int64_t> next;
        for (const auto& pan : fields_)
            for (const FieldState& s : pan)
                if (s.due && (!next || *s.due < *next))
                    next = s.due;
        return next;
    }

    // the fingers due by sample `now` follow the expression
    template <class Pans>
    void run_due(Pans& pans, const PlayerHands& player, const PlayerReach* reach, std::int64_t now)
    {
        const Context<Pans> at{pans, player, reach, now};
        for_each_field(pans, [&](std::size_t p, int f) {
            FieldState& s = state(p, f);
            if (s.due && *s.due <= now)
            {
                s.due.reset();
                follow(p, f, at);
            }
        });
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

    // the hand that plays a field, and how long its arm travels there (samples)
    struct Choice
    {
        std::size_t pan;
        int field;
        Hand hand;
        std::int64_t travel;
    };

    template <class Pans>
    struct Context
    {
        Pans& pans;
        const PlayerHands& player;
        const PlayerReach* reach;
        std::int64_t now;
    };

    template <class Pans>
    static std::size_t played(const Pans& pans)
    {
        return std::min(pans.count(), static_cast<std::size_t>(MAX_PANS_PER_PLAYER));
    }

    template <class Pans>
    static int field_of(const Pans& pans, std::size_t pan, int note)
    {
        const SoundModel* sound = pans.sound(pan);
        return sound != nullptr ? sound->field_of(note) : -1;
    }

    template <class Pans>
    static bool has_note(const Pans& pans, int note)
    {
        for (std::size_t p = 0; p < played(pans); ++p)
            if (field_of(pans, p, note) >= 0)
                return true;
        return false;
    }

    template <class Pans, class Visit>
    static void for_each_field(const Pans& pans, const Visit& visit)
    {
        for (std::size_t p = 0; p < played(pans); ++p)
            if (const SoundModel* sound = pans.sound(p))
                for (int f = 0; f < sound->field_count; ++f)
                    visit(p, f);
    }

    FieldState& state(std::size_t pan, int field) { return fields_[pan][static_cast<std::size_t>(field)]; }

    template <class Pans>
    static const SoundModel& sound_of(const Context<Pans>& at, std::size_t pan)
    {
        return *at.pans.sound(pan);
    }

    // where a field stands, if the player knows
    static const TouchTarget* target(const PlayerReach* reach, std::size_t pan, int field)
    {
        if (reach == nullptr || pan >= reach->instruments.size())
            return nullptr;
        const auto& targets = reach->instruments[pan];
        return field >= 0 && static_cast<std::size_t>(field) < targets.size()
                   ? &targets[static_cast<std::size_t>(field)]
                   : nullptr;
    }

    // the samples `hand`'s arm takes to the field (none if either place is unknown)
    template <class Pans>
    std::int64_t travel(Hand hand, std::size_t pan, int field, const Context<Pans>& at) const
    {
        const std::optional<Vector3> from = hands_.where(hand);
        const TouchTarget* to = target(at.reach, pan, field);
        if (!from || to == nullptr)
            return 0;
        const double seconds = HandTravel::seconds(*from, to->centre, to->width);
        return static_cast<std::int64_t>(std::ceil(seconds * sound_of(at, pan).sample_rate));
    }

    // whether `hand` plays hand pan `pan` at all
    bool allowed(Hand hand, std::size_t pan) const { return limbs_[pan].has(TwoHands::limb(hand)); }

    // whether `hand` can touch the field now: one that plays it, free, its finger ready, its arm there
    template <class Pans>
    bool ready(Hand hand, std::size_t pan, int field, const Context<Pans>& at) const
    {
        return allowed(hand, pan) && !hands_.holding(hand) && at.now >= ready_at(hand, pan, field, at);
    }

    template <class Pans>
    std::int64_t ready_at(Hand hand, std::size_t pan, int field, const Context<Pans>& at) const
    {
        const std::int64_t tap = recovery_samples(sound_of(at, pan).sample_rate, at.player.tap_rate);
        return hands_.ready_at(hand, std::max(tap, travel(hand, pan, field, at)));
    }

    // the hand that plays a gesture on a field (both ready for a harmonic, the first one striking), if one can
    template <class Pans>
    std::optional<Choice> take(HandChoice choice, std::size_t pan, int field, bool both, const Context<Pans>& at) const
    {
        const std::optional<Hand> chosen = TwoHands::chosen(choice);
        const Hand first =
            chosen ? *chosen : called(sound_of(at, pan).fields[static_cast<std::size_t>(field)].position, at.player);
        const bool first_ready = ready(first, pan, field, at);
        const bool other_ready = ready(TwoHands::other(first), pan, field, at);
        std::optional<Hand> hand;
        if (both)
            hand = first_ready && other_ready ? std::optional<Hand>(first) : std::nullopt;
        else if (first_ready)
            hand = first;
        else if (!chosen && other_ready)
            hand = TwoHands::other(first);
        if (!hand)
            return std::nullopt;
        return Choice{pan, field, *hand, travel(*hand, pan, field, at)};
    }

    template <class Pans>
    void touch(Hand hand, std::size_t pan, int field, const Context<Pans>& at)
    {
        const TouchTarget* where = target(at.reach, pan, field);
        hands_.touch(hand, at.now, where != nullptr ? std::optional<Vector3>(where->centre) : std::nullopt);
    }

    template <class Pans>
    void strike(const Gesture& gesture, const Choice& chosen, bool harmonic, const Context<Pans>& at)
    {
        const std::size_t p = chosen.pan;
        const int f = chosen.field;
        if (harmonic || gesture.press > 0.0)
            lift(p, f, at); // a finger left on the field makes way for this one
        const TouchPoint point = harmonic ? harmonic_strike(gesture.bend) : gesture.point;
        FieldState& s = state(p, f);
        s.held = gesture.held;
        s.struck_by = chosen.hand;
        s.struck = point;
        touch(chosen.hand, p, f, at);
        if (harmonic)
        {
            touch(TwoHands::other(chosen.hand), p, f, at);
            lay(p, f, TwoHands::other(chosen.hand), harmonic_finger(gesture.bend), gesture.press, at);
        }
        else if (gesture.press > 0.0)
            lay(p, f, chosen.hand, point, gesture.press, at);
        at.pans.strike(p, gesture.note, hand_velocity(gesture.velocity, chosen.hand, at.player), point, chosen.hand);
    }

    // the finger of a held field where the expression wants it: none, a harmonic's (the hand that did not strike), a
    // muted note's (the hand that struck, where it struck); a finger there slides, a hand not ready yet is waited for
    template <class Pans>
    void follow(std::size_t pan, int field, const Context<Pans>& at)
    {
        FieldState& s = state(pan, field);
        if (!s.held)
            return;
        const bool harmonic = bend_ != 0.0;
        if (!harmonic && press_ <= 0.0)
        {
            lift(pan, field, at);
            return;
        }
        const TouchPoint point = harmonic ? harmonic_finger(bend_) : s.struck;
        if (s.finger)
        {
            at.pans.lay(pan, note_of(at, pan, field), point, RestingFinger::force(press_), *s.finger);
            return;
        }
        const Hand hand = harmonic ? TwoHands::other(s.struck_by) : s.struck_by;
        if (hands_.holding(hand) || !allowed(hand, pan))
            return;
        if (!ready(hand, pan, field, at))
        {
            s.due = ready_at(hand, pan, field, at);
            return;
        }
        touch(hand, pan, field, at);
        lay(pan, field, hand, point, press_, at);
    }

    template <class Pans>
    static int note_of(const Context<Pans>& at, std::size_t pan, int field)
    {
        return sound_of(at, pan).fields[static_cast<std::size_t>(field)].note;
    }

    template <class Pans>
    void lay(std::size_t pan, int field, Hand hand, TouchPoint point, double press, const Context<Pans>& at)
    {
        FieldState& s = state(pan, field);
        hands_.hold(hand);
        s.finger = hand;
        s.due.reset();
        at.pans.lay(pan, note_of(at, pan, field), point, RestingFinger::force(press), hand);
    }

    // the finger on the field lifts (if one lies there, or waits for its hand)
    template <class Pans>
    void lift(std::size_t pan, int field, const Context<Pans>& at)
    {
        FieldState& s = state(pan, field);
        s.due.reset();
        if (s.finger)
            hands_.release(*s.finger);
        s.finger.reset();
        at.pans.lift(pan, note_of(at, pan, field));
    }

    // the hand a field calls for: its side's, or in the middle the one that did not play last
    Hand called(double position, const PlayerHands& player) const
    {
        if (std::fabs(position) > CENTRE_POSITION_TOLERANCE)
            return position > 0.0 ? Hand::right : Hand::left;
        const std::optional<Hand> last = hands_.last();
        return last ? TwoHands::other(*last) : TwoHands::strong(player.handedness);
    }

    static std::array<LimbSet, static_cast<std::size_t>(MAX_PANS_PER_PLAYER)> both_hands()
    {
        std::array<LimbSet, static_cast<std::size_t>(MAX_PANS_PER_PLAYER)> all;
        all.fill(TwoHands::limbs());
        return all;
    }

    TwoHands hands_;
    std::array<std::array<FieldState, static_cast<std::size_t>(MAX_FIELDS)>,
               static_cast<std::size_t>(MAX_PANS_PER_PLAYER)>
        fields_{};
    std::array<LimbSet, static_cast<std::size_t>(MAX_PANS_PER_PLAYER)> limbs_ = both_hands();
    double bend_ = 0.0, press_ = 0.0; // the expression the held notes follow
    std::optional<Hand> taken_;      // the hand of the last gesture played, if it took one
};
} // namespace grms::handpan
