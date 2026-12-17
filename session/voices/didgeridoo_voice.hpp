// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// The didgeridoo in the audio graph (session/instrument_voice.hpp): its bore solved on its own worker
// (instruments/didgeridoo/didgeridoo_solver.hpp, a few seconds when termites ate it), played by its engine
// (instruments/didgeridoo/didgeridoo_engine.hpp) with the lips resolved at the build, from its open end and from its
// player's nose (instruments/didgeridoo/didgeridoo_layout.hpp), each point omnidirectional. Its player
// (session/players/didgeridoo_performer.hpp) tells its engine what they do. The vocal tracts every didgeridoo player
// shapes are resolved once (instruments/didgeridoo/tongue_modes.hpp) and shared.
#pragma once

#include <memory>
#include <vector>

#include "instruments/didgeridoo/didgeridoo_engine.hpp"
#include "instruments/didgeridoo/didgeridoo_layout.hpp"
#include "instruments/didgeridoo/didgeridoo_solver.hpp"
#include "instruments/didgeridoo/solved_lips.hpp"
#include "instruments/didgeridoo/tongue_modes.hpp"
#include "instruments/didgeridoo/vocal_tract_network.hpp"
#include "kit/solver_worker.hpp"
#include "models/air_conditions.hpp"
#include "models/didgeridoo/bore_request.hpp"
#include "models/didgeridoo/didgeridoo_model.hpp"
#include "models/pose.hpp"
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
        return playing_ != nullptr ? didgeridoo::DidgeridooLayout::POINTS : 0;
    }

    void render(float* const* points, int count) override { engine_.render_points(points, count); }

    void silence() override { engine_.silence(); }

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
    std::shared_ptr<const Directivity> directivity_ = std::make_shared<const Omnidirectional>();
};
} // namespace grms
