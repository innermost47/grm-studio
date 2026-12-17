// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// A didgeridoo player's mouth in the audio graph (session/instrument_player.hpp): the didgeridoo at their lips
// (session/voices/didgeridoo_voice.hpp), its parts read along the song's clock. Its song is made on the message thread:
// where each part plays (models/part_schedule.hpp) and each part as its player articulates it in front of the bore
// solved last (instruments/didgeridoo/part_performance.hpp), given to the voice, which reads it as it renders; at
// each block the player tells it where the clock is, and lets go when they leave the graph. Nothing it does waits
// for a sample: the graph's block is never cut for it. Gestures do not reach a mouth: each one is refused.
#pragma once

#include <atomic>
#include <cstddef>
#include <cstdint>
#include <memory>
#include <optional>
#include <stdexcept>
#include <utility>
#include <variant>
#include <vector>

#include "instruments/didgeridoo/didgeridoo_song.hpp"
#include "instruments/didgeridoo/part_performance.hpp"
#include "instruments/didgeridoo/solved_lips.hpp"
#include "models/clock_block.hpp"
#include "models/didgeridoo/didgeridoo_body.hpp"
#include "models/gesture.hpp"
#include "models/instrument_body.hpp"
#include "models/part_schedule.hpp"
#include "session/instrument_player.hpp"
#include "session/voices/didgeridoo_voice.hpp"

namespace grms
{
class DidgeridooPerformer final : public InstrumentPlayer
{
public:
    // the didgeridoo `voice`, the graph's voice `instrument`
    DidgeridooPerformer(std::size_t instrument, DidgeridooVoice* voice) : instruments_{instrument}, voice_(voice)
    {
        if (voice_ == nullptr)
            throw std::invalid_argument("a didgeridoo player without a didgeridoo");
    }

    const std::vector<std::size_t>& instruments() const override { return instruments_; }

    // its parts, as the player plays them in front of the bore solved last, and where they play
    void set_song(std::size_t, const InstrumentBody& body, const PartSchedule& schedule) override
    {
        const auto* didgeridoo = std::get_if<didgeridoo::DidgeridooBody>(&body);
        const std::shared_ptr<const didgeridoo::DidgeridooModel> model = voice_->model();
        std::vector<didgeridoo::PartPerformance> parts;
        if (didgeridoo != nullptr && model != nullptr)
        {
            const didgeridoo::PlayerTuning tuning =
                didgeridoo::PartPerformance::tuning(*model, didgeridoo::SOLVED_LIPS);
            for (const didgeridoo::DidgeridooPart& part : didgeridoo->parts)
                parts.emplace_back(part, tuning);
        }
        voice_->set_song(std::make_unique<didgeridoo::DidgeridooSong>(schedule, std::move(parts)));
    }

    void update() override {}

    void follow(const ClockBlock& block, std::int64_t start) override { voice_->follow(block, start); }

    void play(const Gesture&, std::optional<std::size_t>, std::int64_t) override
    {
        refused_.fetch_add(1, std::memory_order_relaxed);
    }

    void let_go(std::int64_t) override { voice_->let_go(); }

    std::optional<std::int64_t> next_due() const override { return std::nullopt; }
    void run_due(std::int64_t) override {}

    std::uint64_t refused() override { return refused_.exchange(0, std::memory_order_relaxed); }

private:
    std::vector<std::size_t> instruments_;
    DidgeridooVoice* voice_;
    std::atomic<std::uint64_t> refused_{0};
};
} // namespace grms
