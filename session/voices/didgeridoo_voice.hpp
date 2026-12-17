// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// The didgeridoo in the audio graph (session/instrument_voice.hpp): its bore solved on its own worker
// (instruments/didgeridoo/didgeridoo_solver.hpp, a few seconds when termites ate it), played by its engine
// (instruments/didgeridoo/didgeridoo_engine.hpp) with the lips resolved at the build, from its open end and from its
// player's nose (instruments/didgeridoo/didgeridoo_layout.hpp), each point omnidirectional. Its player
// (session/players/didgeridoo_performer.hpp) gives it its song (instruments/didgeridoo/didgeridoo_song.hpp) and tells
// it where the clock is at each block; rendering, it reads what the player does every CONTROL_SAMPLES samples of the
// graph's count, never cutting the graph's block. The vocal tracts every didgeridoo player
// shapes are resolved once (instruments/didgeridoo/tongue_modes.hpp) and shared. The bore's free modes sing with the
// other instruments through the room's air, at its open end (instruments/didgeridoo/bore_resonances.hpp).
#pragma once

#include <complex>
#include <cstddef>
#include <algorithm>
#include <cstdint>
#include <memory>
#include <vector>

#include "instruments/didgeridoo/bore_resonances.hpp"
#include "constants/didgeridoo/player.hpp"
#include "instruments/didgeridoo/didgeridoo_engine.hpp"
#include "instruments/didgeridoo/didgeridoo_layout.hpp"
#include "instruments/didgeridoo/didgeridoo_song.hpp"
#include "instruments/didgeridoo/didgeridoo_solver.hpp"
#include "instruments/didgeridoo/solved_lips.hpp"
#include "instruments/didgeridoo/tongue_modes.hpp"
#include "instruments/didgeridoo/vocal_tract_network.hpp"
#include "kit/mailbox.hpp"
#include "kit/solver_worker.hpp"
#include "models/clock_block.hpp"
#include "models/air_conditions.hpp"
#include "models/didgeridoo/bore_request.hpp"
#include "models/didgeridoo/didgeridoo_model.hpp"
#include "models/pose.hpp"
#include "models/resonance.hpp"
#include "models/source_placement.hpp"
#include "scene/sources/omnidirectional.hpp"
#include "session/instrument_voice.hpp"

namespace grms
{
class DidgeridooVoice final : public InstrumentVoice
{
public:
    // a didgeridoo played at `sample_rate`, in `air`
    DidgeridooVoice(double sample_rate, const AirConditions& air)
        : engine_(tongues(), didgeridoo::SOLVED_LIPS, sample_rate, air)
    {
    }
    DidgeridooVoice(const DidgeridooVoice&) = delete;
    DidgeridooVoice& operator=(const DidgeridooVoice&) = delete;

    // message thread: the bore to solve next
    void request(const didgeridoo::BoreRequest& request) { worker_.request(request); }

    void wait_idle() const override { worker_.wait_idle(); }
    bool solved() const override { return worker_.shown_model() != nullptr; }

    // message thread: the last bore solved (null before the first)
    std::shared_ptr<const didgeridoo::DidgeridooModel> model() const { return worker_.shown_model(); }

    std::vector<SourcePlacement> points() const override
    {
        std::vector<SourcePlacement> placed;
        if (const std::shared_ptr<const didgeridoo::DidgeridooModel> solved = worker_.shown_model())
            for (const Pose& point : didgeridoo::DidgeridooLayout::points(solved->length))
                placed.push_back({point, directivity_});
        return placed;
    }

    int max_points() const override { return didgeridoo::DidgeridooLayout::POINTS; }

    int update() override
    {
        const didgeridoo::DidgeridooModel* newest = worker_.take();
        if (newest != playing_)
        {
            playing_ = newest;
            engine_.set_model(newest);
        }
        song_ = song_box_.take();
        return playing_ != nullptr ? didgeridoo::DidgeridooLayout::POINTS : 0;
    }

    // message thread: what it plays along the song from now on
    void set_song(std::unique_ptr<didgeridoo::DidgeridooSong> song) { song_box_.post(std::move(song)); }

    // audio thread: the clock over the block that begins at sample `start` of the graph's count, its player there
    void follow(const ClockBlock& block, std::int64_t start)
    {
        block_ = block;
        block_start_ = cursor_ = start;
        followed_ = true;
    }

    // audio thread: its player gone, no one blows until one follows the clock again
    void let_go()
    {
        followed_ = false;
        engine_.play({});
    }

    // the points, what the player does read at every CONTROL_SAMPLES samples of the graph's count (and at the first)
    void render(float* const* points, int count) override
    {
        for (int done = 0; done < count;)
        {
            const std::int64_t step = cursor_ % didgeridoo::CONTROL_SAMPLES;
            if (followed_ && (step == 0 || !controlled_))
                engine_.play(song_ != nullptr ? song_->at(block_, static_cast<double>(cursor_ - block_start_))
                                              : didgeridoo::Playing{});
            controlled_ = followed_;
            const int run = static_cast<int>(
                std::min<std::int64_t>(count - done, didgeridoo::CONTROL_SAMPLES - step));
            float* const shifted[] = {points[0] + done, points[1] + done};
            engine_.render_points(shifted, run);
            done += run;
            cursor_ += run;
        }
    }

    void silence() override { engine_.silence(); }

    std::vector<Resonance> resonances() const override
    {
        const std::shared_ptr<const didgeridoo::DidgeridooModel> solved = worker_.shown_model();
        return solved != nullptr ? didgeridoo::BoreResonances::of(*solved) : std::vector<Resonance>{};
    }

    // a mode's velocity at the open end: its flow there over the open end's area
    std::complex<double> resonance(std::size_t index) const override
    {
        return playing_ != nullptr ? engine_.mode_flow(index) / playing_->end_area : std::complex<double>{};
    }

    void excite(std::size_t index, std::complex<double> change) override
    {
        if (playing_ != nullptr)
            engine_.add_mode_flow(index, change * playing_->end_area);
    }

    // audio thread: its engine, for its player
    didgeridoo::DidgeridooEngine& engine() { return engine_; }

    // the vocal tracts of every didgeridoo player, resolved once
    static std::shared_ptr<const didgeridoo::TongueModes> tongues()
    {
        static const auto shared = std::make_shared<const didgeridoo::TongueModes>(
            didgeridoo::VocalTractNetwork::low_tongue(), didgeridoo::VocalTractNetwork::high_tongue());
        return shared;
    }

private:
    didgeridoo::DidgeridooSolver solver_;
    SolverWorker<didgeridoo::BoreRequest, didgeridoo::DidgeridooModel> worker_{solver_};
    didgeridoo::DidgeridooEngine engine_;
    const didgeridoo::DidgeridooModel* playing_ = nullptr;
    Mailbox<didgeridoo::DidgeridooSong> song_box_;
    const didgeridoo::DidgeridooSong* song_ = nullptr;
    ClockBlock block_{};
    std::int64_t block_start_ = 0;
    std::int64_t cursor_ = 0;   // the graph's sample rendered next
    bool followed_ = false;     // a player follows the clock
    bool controlled_ = false;   // what the player does was read since they began to follow
    std::shared_ptr<const Directivity> directivity_ = std::make_shared<const Omnidirectional>();
};
} // namespace grms
