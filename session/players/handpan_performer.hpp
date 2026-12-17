// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// A hand pan player in the audio graph (session/instrument_player.hpp): their two hands
// (instruments/handpan/handpan_player.hpp) on the hand pans they play (session/voices/handpan_voice.hpp), each at
// its sample. Who they are (models/player_hands.hpp), where each field stands in the room (models/player_reach.hpp) and
// the hands their stand leaves each hand pan (models/stand_limbs.hpp) come from the message thread through mailboxes, taken at the start of a block. Each strike, laid finger and lift
// is told to the interface as the hands played it, each gesture refused as asked.
#pragma once

#include <atomic>
#include <cstddef>
#include <cstdint>
#include <memory>
#include <optional>
#include <utility>
#include <vector>

#include "instruments/handpan/handpan_player.hpp"
#include "kit/mailbox.hpp"
#include "models/gesture.hpp"
#include "models/handpan/sound_model.hpp"
#include "models/player_hands.hpp"
#include "models/player_reach.hpp"
#include "models/stand_limbs.hpp"
#include "session/instrument_player.hpp"
#include "session/voices/handpan_voice.hpp"

namespace grms
{
class HandpanPerformer final : public InstrumentPlayer
{
public:
    // `pans` played, the graph's voices `instruments` (in the same order); who plays them
    HandpanPerformer(std::vector<std::size_t> instruments, std::vector<HandpanVoice*> pans, const PlayerHands& hands)
        : pans_{std::move(pans), std::move(instruments), this}
    {
        set_hands(hands);
    }

    // message thread: who plays, from the next block on
    void set_hands(const PlayerHands& hands) override { hands_box_.post(std::make_unique<PlayerHands>(hands)); }

    // message thread: where each field of each hand pan stands, from the next block on
    void set_reach(const PlayerReach& reach) override { reach_box_.post(std::make_unique<PlayerReach>(reach)); }

    // message thread: the hands each hand pan is played with, from the next block on
    void set_limbs(const StandLimbs& limbs) override { limbs_box_.post(std::make_unique<StandLimbs>(limbs)); }

    bool has_note(int note) const override
    {
        for (std::size_t p = 0; p < pans_.count(); ++p)
            if (pans_.sound(p) != nullptr && pans_.sound(p)->field_of(note) >= 0)
                return true;
        return false;
    }

    const std::vector<std::size_t>& instruments() const override { return pans_.instruments; }

    void update() override
    {
        hands_ = hands_box_.take();
        reach_ = reach_box_.take();
        if (const StandLimbs* limbs = limbs_box_.take())
            for (std::size_t p = 0; p < limbs->instruments.size(); ++p)
                player_.set_limbs(p, limbs->instruments[p]);
    }

    void play(const Gesture& gesture, std::optional<std::size_t> instrument, std::int64_t now) override
    {
        pans_.now = now;
        if (hands_ == nullptr || player_.play(gesture, instrument, pans_, *hands_, reach_, now))
            return;
        refused_.fetch_add(1, std::memory_order_relaxed);
        for (std::size_t p = 0; p < pans_.count(); ++p)
            if ((!instrument || *instrument == p) && pans_.sound(p) != nullptr &&
                pans_.sound(p)->field_of(gesture.note) >= 0)
            {
                const std::optional<Hand> hand = gesture.hand == HandChoice::left    ? std::optional<Hand>(Hand::left)
                                                 : gesture.hand == HandChoice::right ? std::optional<Hand>(Hand::right)
                                                                                     : std::nullopt;
                tell({pans_.instruments[p], now, gesture.note, gesture.kind, gesture.velocity, gesture.point, hand, 0.0,
                      true});
                return;
            }
    }

    void let_go(std::int64_t now) override
    {
        pans_.now = now;
        if (hands_ != nullptr)
            player_.let_go(pans_, *hands_, now);
    }

    std::optional<std::int64_t> next_due() const override { return player_.next_due(); }

    void run_due(std::int64_t now) override
    {
        pans_.now = now;
        if (hands_ != nullptr)
            player_.run_due(pans_, *hands_, reach_, now);
    }

    std::uint64_t refused() override { return refused_.exchange(0, std::memory_order_relaxed); }

private:
    // the hand pans as the player reaches them, each touch told
    struct Pans
    {
        std::vector<HandpanVoice*> voices;
        std::vector<std::size_t> instruments; // the graph's voice of each
        HandpanPerformer* performer;
        std::int64_t now = 0; // the sample being played

        std::size_t count() const { return voices.size(); }
        const handpan::SoundModel* sound(std::size_t pan) const
        {
            return pan < voices.size() ? voices[pan]->sound() : nullptr;
        }
        void strike(std::size_t pan, int note, int velocity, TouchPoint point, Hand hand)
        {
            voices[pan]->engine().strike(note, velocity, point);
            performer->tell({instruments[pan], now, note, TouchKind::strike, velocity, point, hand, 0.0, false});
        }
        void lay(std::size_t pan, int note, TouchPoint point, double force, Hand hand)
        {
            voices[pan]->engine().lay(note, point, force);
            performer->tell({instruments[pan], now, note, TouchKind::rest, 0, point, hand, force, false});
        }
        void lift(std::size_t pan, int note)
        {
            voices[pan]->engine().lift(note);
            performer->tell({instruments[pan], now, note, TouchKind::lift, 0, {}, std::nullopt, 0.0, false});
        }
    };

    Pans pans_;
    handpan::HandpanPlayer player_;
    Mailbox<PlayerHands> hands_box_;
    Mailbox<PlayerReach> reach_box_;
    Mailbox<StandLimbs> limbs_box_;
    const PlayerHands* hands_ = nullptr;
    const PlayerReach* reach_ = nullptr;
    std::atomic<std::uint64_t> refused_{0};
};
} // namespace grms
