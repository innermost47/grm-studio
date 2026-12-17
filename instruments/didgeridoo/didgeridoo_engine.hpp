// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// The didgeridoo played on the audio thread: its loop (instruments/didgeridoo/didgeridoo_loop.hpp) and the player's
// nose (instruments/didgeridoo/nose_breath.hpp), rendered in blocks from its two points
// (instruments/didgeridoo/didgeridoo_layout.hpp), each a monopole: the pressure a source reference distance away,
// p = rho / (4 pi r) dU/dt (Pa). What the player does is set between two blocks. A solved bore
// (models/didgeridoo/didgeridoo_model.hpp) is set without allocating: the loop has room for the most modes a bore may
// have; it starts at rest, the player still blowing. Silent without a bore, and when silenced: at rest, no one
// blowing.
#pragma once

#include <algorithm>
#include <complex>
#include <cstddef>
#include <memory>
#include <numbers>

#include "constants/didgeridoo/bore.hpp"
#include "constants/scene.hpp"
#include "instruments/didgeridoo/didgeridoo_layout.hpp"
#include "instruments/didgeridoo/didgeridoo_loop.hpp"
#include "instruments/didgeridoo/nose_breath.hpp"
#include "instruments/didgeridoo/tongue_modes.hpp"
#include "models/air_conditions.hpp"
#include "models/didgeridoo/didgeridoo_model.hpp"
#include "models/didgeridoo/lip_calibration.hpp"
#include "models/didgeridoo/playing.hpp"
#include "modules/propagation/air_density.hpp"

namespace grms::didgeridoo
{
class DidgeridooEngine
{
public:
    DidgeridooEngine(std::shared_ptr<const TongueModes> tongues, const LipCalibration& lips, double sample_rate,
                     const AirConditions& air = {})
        : tongues_(std::move(tongues)), lips_(lips), sample_rate_(sample_rate), air_(air),
          loop_(*tongues_, sample_rate, air), nose_(sample_rate, air),
          radiated_(AirDensity::of(air) / (4.0 * std::numbers::pi * scene::SOURCE_REFERENCE_DISTANCE))
    {
        loop_.reserve(MAX_BORE_MODES);
    }

    // audio thread: the bore played from now on (null: none), its modes within MAX_BORE_MODES
    void set_model(const DidgeridooModel* model)
    {
        model_ = model;
        if (model != nullptr)
            loop_.prepare(model->bore, lips_);
    }

    // audio thread: every sound stopped, the column and the nose at rest, no one blowing
    void silence()
    {
        if (model_ != nullptr)
            loop_.prepare(model_->bore, lips_);
        nose_ = NoseBreath(sample_rate_, air_);
        play({});
    }

    // audio thread: what the player does from the next sample on
    void play(const Playing& playing)
    {
        loop_.play(playing);
        breathing_in_ = playing.cheeks;
    }

    // audio thread: `count` samples of each point, the open end then the nose (Pa)
    void render_points(float* const* points, int count)
    {
        if (model_ == nullptr)
        {
            for (int p = 0; p < DidgeridooLayout::POINTS; ++p)
                std::fill(points[p], points[p] + count, 0.0f);
            return;
        }
        for (int n = 0; n < count; ++n)
        {
            points[DidgeridooLayout::OPEN_END][n] = static_cast<float>(radiated_ * loop_.step());
            points[DidgeridooLayout::NOSE][n] = static_cast<float>(radiated_ * nose_.step(loop_.flow(), breathing_in_));
        }
    }

    // audio thread: free mode `n` of the bore played, its flow out of the open end (complex, m3/s), and a change of it
    // from outside; nothing without a bore
    std::complex<double> mode_flow(std::size_t n) const
    {
        return model_ != nullptr ? loop_.mode_flow(n) : std::complex<double>{};
    }
    void add_mode_flow(std::size_t n, std::complex<double> change)
    {
        if (model_ != nullptr)
            loop_.add_mode_flow(n, change);
    }

    // the loop, for what it measures (the lips' flow, the mouth's pressure)
    const DidgeridooLoop& loop() const { return loop_; }

private:
    std::shared_ptr<const TongueModes> tongues_;
    LipCalibration lips_;
    double sample_rate_;
    AirConditions air_;
    DidgeridooLoop loop_;
    NoseBreath nose_;
    double radiated_;
    const DidgeridooModel* model_ = nullptr;
    bool breathing_in_ = false;
};
} // namespace grms::didgeridoo
