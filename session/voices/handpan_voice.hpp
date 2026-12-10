// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// The hand pan in the audio graph (session/instrument_voice.hpp): solved on its own worker (kit/solver_worker.hpp),
// played from each field and from its Gu (instruments/handpan/handpan_engine.hpp), placed on its shell
// (instruments/handpan/shell_layout.hpp), each point omnidirectional (the multipoles of the modes are in their levels).
// Each gesture goes through the player's two hands (instruments/handpan/handpan_player.hpp), at its sample: the
// voice counts the samples it renders, and stops at the sample a finger waits for (a muted note's, a harmonic's).
#pragma once

#include <array>
#include <atomic>
#include <cstdint>
#include <memory>
#include <optional>
#include <vector>

#include "constants/handpan/sound.hpp"
#include "instruments/handpan/handpan_engine.hpp"
#include "instruments/handpan/handpan_model.hpp"
#include "instruments/handpan/handpan_player.hpp"
#include "instruments/handpan/handpan_solver.hpp"
#include "instruments/handpan/shell_layout.hpp"
#include "kit/mailbox.hpp"
#include "kit/solver_worker.hpp"
#include "models/handpan/engine_output.hpp"
#include "models/handpan/solve_request.hpp"
#include "models/player_hands.hpp"
#include "models/pose.hpp"
#include "models/source_placement.hpp"
#include "scene/sources/omnidirectional.hpp"
#include "session/instrument_voice.hpp"

namespace grms
{
class HandpanVoice final : public InstrumentVoice
{
public:
    explicit HandpanVoice(const PlayerHands& player = {}) { set_player(player); }
    HandpanVoice(const HandpanVoice&) = delete;
    HandpanVoice& operator=(const HandpanVoice&) = delete;

    // message thread: the instrument to solve next (its scale, its air, the sample rate...)
    void request(const handpan::SolveRequest& request) { worker_.request(request); }

    // message thread: who plays it from the next block on
    void set_player(const PlayerHands& player) { player_box_.post(std::make_unique<PlayerHands>(player)); }

    // message thread: blocks until every request made so far is solved (offline renders, tests)
    void wait_idle() const { worker_.wait_idle(); }

    // message thread: the last instrument solved (null before the first)
    std::shared_ptr<const handpan::HandpanModel> model() const { return worker_.shown_model(); }

    std::vector<SourcePlacement> points() const override
    {
        std::vector<SourcePlacement> placed;
        if (const std::shared_ptr<const handpan::HandpanModel> solved = worker_.shown_model())
            for (const Pose& point : handpan::ShellLayout::points(solved->sound()))
                placed.push_back({point, directivity_});
        return placed;
    }

    int max_points() const override { return handpan::MAX_FIELDS + 1; }

    int update() override
    {
        const handpan::HandpanModel* newest = worker_.take();
        if (newest != playing_)
        {
            playing_ = newest;
            engine_.set_model(newest != nullptr ? &newest->sound() : nullptr);
        }
        player_ = player_box_.take();
        return engine_.channel_count();
    }

    void play(const Gesture& gesture) override
    {
        if (playing_ == nullptr || player_ == nullptr)
            return;
        if (!hands_.play(gesture, playing_->sound(), *player_, clock_, engine_))
            refused_.fetch_add(1, std::memory_order_relaxed);
    }

    std::uint64_t refused() override { return refused_.exchange(0, std::memory_order_relaxed); }

    void render(float* const* points, int count) override
    {
        std::array<float*, static_cast<std::size_t>(handpan::MAX_FIELDS) + 1> at{};
        const auto channels = static_cast<std::size_t>(engine_.channel_count());
        for (int done = 0; done < count;)
        {
            std::optional<std::int64_t> due = hands_.next_due();
            if (due && *due <= clock_)
            {
                if (playing_ != nullptr && player_ != nullptr)
                {
                    hands_.run_due(playing_->sound(), *player_, clock_, engine_);
                    continue;
                }
                due.reset();
            }
            const int until = due && *due < clock_ + (count - done) ? done + static_cast<int>(*due - clock_) : count;
            for (std::size_t p = 0; p < channels; ++p)
                at[p] = points[p] + done;
            engine_.render_points(at.data(), until - done);
            clock_ += until - done;
            done = until;
        }
    }

    void silence() override { engine_.silence(); }

private:
    handpan::HandpanSolver solver_;
    SolverWorker<handpan::SolveRequest, handpan::HandpanModel> worker_{solver_};
    handpan::HandpanEngine engine_{handpan::EngineOutput::points};
    const handpan::HandpanModel* playing_ = nullptr;
    Mailbox<PlayerHands> player_box_;
    const PlayerHands* player_ = nullptr;
    handpan::HandpanPlayer hands_;
    std::int64_t clock_ = 0; // samples rendered: the player's time
    std::atomic<std::uint64_t> refused_{0};
    std::shared_ptr<const Directivity> directivity_ = std::make_shared<const Omnidirectional>();
};
} // namespace grms
