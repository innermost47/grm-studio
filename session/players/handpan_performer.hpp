// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// A hand pan player in the audio graph (session/instrument_player.hpp): their two hands
// (instruments/handpan/handpan_player.hpp) on the hand pans they play (session/voices/handpan_voice.hpp), each at
// its sample. Who they are (models/player_hands.hpp) and where each field stands in the room (models/player_reach.hpp)
// come from the message thread through mailboxes, taken at the start of a block.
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
#include "session/instrument_player.hpp"
#include "session/voices/handpan_voice.hpp"

namespace grms
{
class HandpanPerformer final : public InstrumentPlayer
{
public:
    // `pans` played, the graph's voices `instruments` (in the same order); who plays them
    HandpanPerformer(std::vector<std::size_t> instruments, std::vector<HandpanVoice*> pans, const PlayerHands& hands)
        : instruments_(std::move(instruments)), pans_{std::move(pans)}
    {
        set_hands(hands);
    }

    // message thread: who plays, from the next block on
    void set_hands(const PlayerHands& hands) { hands_box_.post(std::make_unique<PlayerHands>(hands)); }

    // message thread: where each field of each hand pan stands, from the next block on
    void set_reach(const PlayerReach& reach) { reach_box_.post(std::make_unique<PlayerReach>(reach)); }

    const std::vector<std::size_t>& instruments() const override { return instruments_; }

    void update() override
    {
        hands_ = hands_box_.take();
        reach_ = reach_box_.take();
    }

    void play(const Gesture& gesture, std::optional<std::size_t> instrument, std::int64_t now) override
    {
        if (hands_ != nullptr && !player_.play(gesture, instrument, pans_, *hands_, reach_, now))
            refused_.fetch_add(1, std::memory_order_relaxed);
    }

    std::optional<std::int64_t> next_due() const override { return player_.next_due(); }

    void run_due(std::int64_t now) override
    {
        if (hands_ != nullptr)
            player_.run_due(pans_, *hands_, reach_, now);
    }

    std::uint64_t refused() override { return refused_.exchange(0, std::memory_order_relaxed); }

private:
    // the hand pans as the player reaches them
    struct Pans
    {
        std::vector<HandpanVoice*> voices;

        std::size_t count() const { return voices.size(); }
        const handpan::SoundModel* sound(std::size_t pan) const
        {
            return pan < voices.size() ? voices[pan]->sound() : nullptr;
        }
        void strike(std::size_t pan, int note, int velocity, TouchPoint point)
        {
            voices[pan]->engine().strike(note, velocity, point);
        }
        void lay(std::size_t pan, int note, TouchPoint point, double force)
        {
            voices[pan]->engine().lay(note, point, force);
        }
        void lift(std::size_t pan, int note) { voices[pan]->engine().lift(note); }
    };

    std::vector<std::size_t> instruments_;
    Pans pans_;
    handpan::HandpanPlayer player_;
    Mailbox<PlayerHands> hands_box_;
    Mailbox<PlayerReach> reach_box_;
    const PlayerHands* hands_ = nullptr;
    const PlayerReach* reach_ = nullptr;
    std::atomic<std::uint64_t> refused_{0};
};
} // namespace grms
