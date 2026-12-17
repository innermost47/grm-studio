// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// A didgeridoo player's mouth in the audio graph (session/instrument_player.hpp): the didgeridoo at their lips
// (session/voices/didgeridoo_voice.hpp), its parts read along the song's clock. Its song comes from the message thread
// through a mailbox: where each part plays (models/part_schedule.hpp) and each part as its player articulates it in
// front of this bore (instruments/didgeridoo/part_performance.hpp), made off the audio thread. Every CONTROL_SAMPLES
// samples of the graph's count the player looks where the clock is and does what the part playing there means
// (nothing where none plays, nor while the clock stands still); it lets go when it leaves the graph. Gestures do not
// reach a mouth: each one is refused.
#pragma once

#include <atomic>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <memory>
#include <optional>
#include <stdexcept>
#include <utility>
#include <variant>
#include <vector>

#include "constants/didgeridoo/player.hpp"
#include "constants/transport.hpp"
#include "instruments/didgeridoo/part_performance.hpp"
#include "instruments/didgeridoo/solved_lips.hpp"
#include "kit/mailbox.hpp"
#include "models/clock_block.hpp"
#include "models/didgeridoo/didgeridoo_body.hpp"
#include "models/didgeridoo/playing.hpp"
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
        auto song = std::make_unique<Song>();
        song->schedule = schedule;
        if (didgeridoo != nullptr && model != nullptr)
        {
            const didgeridoo::PlayerTuning tuning =
                didgeridoo::PartPerformance::tuning(*model, didgeridoo::SOLVED_LIPS);
            for (const didgeridoo::DidgeridooPart& part : didgeridoo->parts)
                song->parts.emplace_back(part, tuning);
        }
        song_box_.post(std::move(song));
    }

    void update() override { song_ = song_box_.take(); }

    void follow(const ClockBlock& block, std::int64_t start) override
    {
        block_ = block;
        block_start_ = start;
    }

    void play(const Gesture&, std::optional<std::size_t>, std::int64_t) override
    {
        refused_.fetch_add(1, std::memory_order_relaxed);
    }

    void let_go(std::int64_t) override { voice_->engine().play({}); }

    std::optional<std::int64_t> next_due() const override { return next_; }

    void run_due(std::int64_t now) override
    {
        voice_->engine().play(playing_at(now));
        next_ = (now / didgeridoo::CONTROL_SAMPLES + 1) * didgeridoo::CONTROL_SAMPLES;
    }

    std::uint64_t refused() override { return refused_.exchange(0, std::memory_order_relaxed); }

    // what the player does at sample `now` of the graph's count, the clock where it was told: the part playing at
    // its beat, from where that part's stretch began
    didgeridoo::Playing playing_at(std::int64_t now) const
    {
        if (song_ == nullptr || !block_.playing || block_.tempo <= 0.0)
            return {};
        const PartSchedule& schedule = song_->schedule;
        double beat = block_.start_beat + static_cast<double>(now - block_start_) * block_.beats_per_sample;
        if (schedule.length_beats <= 0.0)
            return {};
        if (schedule.loop)
            beat = std::fmod(beat, schedule.length_beats);
        for (const ScheduledPart& stretch : schedule.parts)
            if (beat >= stretch.start && beat < stretch.end && stretch.part >= 0 &&
                static_cast<std::size_t>(stretch.part) < song_->parts.size())
                return song_->parts[static_cast<std::size_t>(stretch.part)].at(
                    beat - stretch.start, transport::SECONDS_PER_MINUTE / block_.tempo);
        return {};
    }

private:
    // what it plays along the song
    struct Song
    {
        PartSchedule schedule;
        std::vector<didgeridoo::PartPerformance> parts;
    };

    std::vector<std::size_t> instruments_;
    DidgeridooVoice* voice_;
    Mailbox<Song> song_box_;
    const Song* song_ = nullptr;
    ClockBlock block_{};
    std::int64_t block_start_ = 0;
    std::int64_t next_ = 0;
    std::atomic<std::uint64_t> refused_{0};
};
} // namespace grms
