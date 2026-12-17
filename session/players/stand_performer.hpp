// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// A player of the audio graph and everything their stand holds (session/instrument_player.hpp): one part of them for
// each kind of instrument they play (a hand pan player's two hands, session/players/handpan_performer.hpp; a didgeridoo
// player's mouth), each playing the instruments of its kind. A gesture for one of their instruments goes to the part
// playing it, as does its song; one for any of their instruments to the first part that has its note (the first part
// when none has it, which refuses it). Who they are reaches every part; where each instrument stands and the limbs
// their stand leaves it reach the part playing it, the song's clock every part. The graph waits for the first finger
// any part waits for; what each part did is told through the player, in the order it was played. A player without
// instruments refuses every gesture.
#pragma once

#include <algorithm>
#include <atomic>
#include <cstddef>
#include <cstdint>
#include <memory>
#include <optional>
#include <stdexcept>
#include <utility>
#include <vector>

#include "models/gesture.hpp"
#include "models/player_hands.hpp"
#include "models/player_reach.hpp"
#include "models/stand_limbs.hpp"
#include "session/instrument_player.hpp"

namespace grms
{
class StandPerformer final : public InstrumentPlayer
{
public:
    // where an instrument of the stand is played: by which part, as which of its instruments
    struct Route
    {
        std::size_t part = 0;
        std::size_t index = 0;
    };

    // `parts` playing the stand's instruments `instruments` (in the stand's order), each by its route
    StandPerformer(std::vector<std::unique_ptr<InstrumentPlayer>> parts, std::vector<std::size_t> instruments,
                   std::vector<Route> routes)
        : parts_(std::move(parts)), instruments_(std::move(instruments)), routes_(std::move(routes))
    {
        if (routes_.size() != instruments_.size())
            throw std::invalid_argument("an instrument of a stand is played by no part of its player");
        for (const Route& route : routes_)
            if (route.part >= parts_.size())
                throw std::invalid_argument("an instrument of a stand is played by a part its player does not have");
        for (const std::unique_ptr<InstrumentPlayer>& part : parts_)
            part->report_to(*this);
    }

    StandPerformer(const StandPerformer&) = delete;
    StandPerformer& operator=(const StandPerformer&) = delete;

    void set_hands(const PlayerHands& hands) override
    {
        for (const std::unique_ptr<InstrumentPlayer>& part : parts_)
            part->set_hands(hands);
    }

    void set_reach(const PlayerReach& reach) override
    {
        std::vector<PlayerReach> split(parts_.size());
        for (std::size_t i = 0; i < routes_.size() && i < reach.instruments.size(); ++i)
            split[routes_[i].part].instruments.push_back(reach.instruments[i]);
        for (std::size_t p = 0; p < parts_.size(); ++p)
            parts_[p]->set_reach(split[p]);
    }

    void set_limbs(const StandLimbs& limbs) override
    {
        std::vector<StandLimbs> split(parts_.size());
        for (std::size_t i = 0; i < routes_.size() && i < limbs.instruments.size(); ++i)
            split[routes_[i].part].instruments.push_back(limbs.instruments[i]);
        for (std::size_t p = 0; p < parts_.size(); ++p)
            parts_[p]->set_limbs(split[p]);
    }

    void set_song(std::size_t instrument, const InstrumentBody& body, const PartSchedule& schedule) override
    {
        if (instrument < routes_.size())
            parts_[routes_[instrument].part]->set_song(routes_[instrument].index, body, schedule);
    }

    void follow(const ClockBlock& block, std::int64_t start) override
    {
        for (const std::unique_ptr<InstrumentPlayer>& part : parts_)
            part->follow(block, start);
    }

    bool has_note(int note) const override
    {
        return std::ranges::any_of(parts_, [note](const auto& part) { return part->has_note(note); });
    }

    const std::vector<std::size_t>& instruments() const override { return instruments_; }

    void update() override
    {
        for (const std::unique_ptr<InstrumentPlayer>& part : parts_)
            part->update();
    }

    void play(const Gesture& gesture, std::optional<std::size_t> instrument, std::int64_t now) override
    {
        if (instrument)
        {
            if (*instrument < routes_.size())
                parts_[routes_[*instrument].part]->play(gesture, routes_[*instrument].index, now);
            else
                refused_.fetch_add(1, std::memory_order_relaxed);
            return;
        }
        if (parts_.empty())
        {
            refused_.fetch_add(1, std::memory_order_relaxed);
            return;
        }
        const auto holder =
            std::ranges::find_if(parts_, [&](const auto& part) { return part->has_note(gesture.note); });
        (holder != parts_.end() ? *holder : parts_.front())->play(gesture, std::nullopt, now);
    }

    void let_go(std::int64_t now) override
    {
        for (const std::unique_ptr<InstrumentPlayer>& part : parts_)
            part->let_go(now);
    }

    std::optional<std::int64_t> next_due() const override
    {
        std::optional<std::int64_t> first;
        for (const std::unique_ptr<InstrumentPlayer>& part : parts_)
            if (const std::optional<std::int64_t> due = part->next_due(); due && (!first || *due < *first))
                first = due;
        return first;
    }

    void run_due(std::int64_t now) override
    {
        for (const std::unique_ptr<InstrumentPlayer>& part : parts_)
            if (const std::optional<std::int64_t> due = part->next_due(); due && *due <= now)
                part->run_due(now);
    }

    std::uint64_t refused() override
    {
        std::uint64_t refused = refused_.exchange(0, std::memory_order_relaxed);
        for (const std::unique_ptr<InstrumentPlayer>& part : parts_)
            refused += part->refused();
        return refused;
    }

private:
    std::vector<std::unique_ptr<InstrumentPlayer>> parts_;
    std::vector<std::size_t> instruments_;
    std::vector<Route> routes_;
    std::atomic<std::uint64_t> refused_{0};
};
} // namespace grms
