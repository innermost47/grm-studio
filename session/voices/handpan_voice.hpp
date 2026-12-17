// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// The hand pan in the audio graph (session/instrument_voice.hpp): solved on its own worker (kit/solver_worker.hpp),
// played from each field and from its Gu (instruments/handpan/handpan_engine.hpp), placed on its shell
// (instruments/handpan/shell_layout.hpp), each point omnidirectional (the multipoles of the modes are in their levels).
// Its player (session/players/handpan_performer.hpp) strikes it, lays and lifts fingers on it through its engine.
#pragma once

#include <complex>
#include <cstddef>
#include <memory>
#include <vector>

#include "constants/handpan/sound.hpp"
#include "instruments/handpan/handpan_engine.hpp"
#include "instruments/handpan/handpan_model.hpp"
#include "instruments/handpan/field_shapes.hpp"
#include "instruments/handpan/handpan_solver.hpp"
#include "instruments/handpan/shell_layout.hpp"
#include "kit/solver_worker.hpp"
#include "models/handpan/engine_output.hpp"
#include "models/handpan/solve_request.hpp"
#include "models/handpan/sound_model.hpp"
#include "models/pose.hpp"
#include "models/resonance.hpp"
#include "models/source_placement.hpp"
#include "scene/sources/omnidirectional.hpp"
#include "session/instrument_voice.hpp"

namespace grms
{
class HandpanVoice final : public InstrumentVoice
{
public:
    // a hand pan of `fields` fields at most (the notes it is ever asked to solve): the points the graph keeps for it
    explicit HandpanVoice(std::size_t fields = handpan::MAX_FIELDS) : max_points_(points_of(fields)) {}
    HandpanVoice(const HandpanVoice&) = delete;
    HandpanVoice& operator=(const HandpanVoice&) = delete;

    // message thread: the instrument to solve next (its scale, its air, the sample rate...)
    void request(const handpan::SolveRequest& request) { worker_.request(request); }

    // message thread: blocks until every request made so far is solved (offline renders, tests)
    void wait_idle() const override { worker_.wait_idle(); }
    bool solved() const override { return worker_.shown_model() != nullptr; }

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

    // the points a hand pan of `fields` fields radiates from: each field, then the Gu
    static constexpr int points_of(std::size_t fields) { return static_cast<int>(fields) + 1; }

    int max_points() const override { return max_points_; }

    int update() override
    {
        const handpan::HandpanModel* newest = worker_.take();
        if (newest != playing_)
        {
            playing_ = newest;
            engine_.set_model(newest != nullptr ? &newest->sound() : nullptr);
        }
        return engine_.channel_count();
    }

    // each mode of each field, at the field's point: index field * FIELD_MODE_COUNT + mode. The air a mode moves is
    // its shape's (FieldShapes::volume_share), not a piston's: a piston of the whole field would radiate the ding's
    // energy faster than the ding decays at all
    std::vector<Resonance> resonances() const override
    {
        std::vector<Resonance> modes;
        if (const std::shared_ptr<const handpan::HandpanModel> solved = worker_.shown_model())
        {
            const handpan::SoundModel& sound = solved->sound();
            for (int f = 0; f < sound.field_count; ++f)
            {
                const handpan::FieldSound& field = sound.fields[static_cast<std::size_t>(f)];
                for (std::size_t m = 0; m < handpan::FIELD_MODE_COUNT; ++m)
                    modes.push_back({static_cast<std::size_t>(f), index_of(f, m), field.modes[m].angular_frequency,
                                     field.modes[m].decay_rate,
                                     field.modes[m].radiating_area * handpan::FieldShapes::volume_shares()[m],
                                     field.modal_mass[m]});
            }
        }
        return modes;
    }

    std::complex<double> resonance(std::size_t index) const override
    {
        return in_model(index) ? engine_.state(field_of(index), mode_of(index)) : std::complex<double>{};
    }

    void excite(std::size_t index, std::complex<double> change) override
    {
        if (in_model(index))
            engine_.add(field_of(index), mode_of(index), change);
    }

    // audio thread: the model it plays (null before the first), and its engine, for its player
    const handpan::SoundModel* sound() const { return playing_ != nullptr ? &playing_->sound() : nullptr; }
    handpan::HandpanEngine& engine() { return engine_; }

    void render(float* const* points, int count) override { engine_.render_points(points, count); }

    void silence() override { engine_.silence(); }

private:
    static std::size_t index_of(int field, std::size_t mode)
    {
        return static_cast<std::size_t>(field) * handpan::FIELD_MODE_COUNT + mode;
    }
    static int field_of(std::size_t index) { return static_cast<int>(index / handpan::FIELD_MODE_COUNT); }
    static int mode_of(std::size_t index) { return static_cast<int>(index % handpan::FIELD_MODE_COUNT); }
    bool in_model(std::size_t index) const { return playing_ != nullptr && field_of(index) < playing_->sound().field_count; }

    int max_points_;
    handpan::HandpanSolver solver_;
    SolverWorker<handpan::SolveRequest, handpan::HandpanModel> worker_{solver_};
    handpan::HandpanEngine engine_{handpan::EngineOutput::points};
    const handpan::HandpanModel* playing_ = nullptr;
    std::shared_ptr<const Directivity> directivity_ = std::make_shared<const Omnidirectional>();
};
} // namespace grms
