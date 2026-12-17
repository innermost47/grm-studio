// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// The didgeridoo's self-sustained loop, played sample by sample: the lips (modules/exciters/lips/lip_valve.hpp) open
// on the mouth's pressure and close on the bore's; the flow through them is Bernoulli's, U = S [2 (p_M - p_D) / rho]^½
// [F06] Eq. (16), with p_L - p_M = Z_V U and p_D = Z_D U, Eqs. (14), (15): the tract and the bore as sums of their
// modes (modules/resonators/modal_response_player.hpp), so that the flow is the root of a quadratic, no iteration.
// What leaves the open end is the bore's transfer of that flow [F06] Eq. (26); the loop gives its rate of change, the
// volume acceleration a listener hears from a point.
//
// The air rushing between the lips is turbulent when they open wide (modules/exciters/turbulence/turbulence_noise.hpp):
// a jet into a duct with no obstacle in its way, as the glottis's is into the tract, so that its noise is the
// aspiration's, a pressure in series with the pressure across the lips [SS87] Eqs. (1), (19) (a choice: no
// measurement of a player's lips gives it); each opening breathes. The lips are solved on the laminar loop
// (models/didgeridoo/air_flow.hpp): a turbulent drone is a draw, its measures no longer smooth in what is solved.
//
// The player (models/didgeridoo/playing.hpp): the pressure behind the tract, the lips' tension (a smaller part of
// them vibrating: lighter, as stiff, their natural frequency raised, the opening a pressure holds them at kept, the
// gain K = A / m growing as its square; a choice, no source measures it), the tongue between the
// two tracts measured (instruments/didgeridoo/tongue_modes.hpp), the voice as
// a second valve on the flow [F06] Eq. (28), its folds shut each cycle or left a little apart (a breathy voice: the
// glottis's narrowest opening a fraction of its widest, a choice), the cheeks' phase of circular breathing. While breathing in, the back
// of the tongue seals the mouth [W24]: no measurement says what the tract is then; the low tongue's is taken (a
// choice), so that the breath is heard as the change of timbre it imposes [W24]. On a bore other than the one the
// lips were solved on, the player tunes them to it by the same law, tightened by the ratio of the two first modes (a
// choice: it holds the drone on every bore a composer may choose, test_bore_designer).
//
// Each free mode of the bore is one pole of both the input impedance and the transfer to the open end, so that the
// flow a mode sends out of the open end and the pressure it holds at the lips are one state in a fixed ratio, the
// ratio of the two residues. A mode driven from outside (the air of the room, session/sympathy/air_sympathy.hpp)
// changes its flow at the open end, and its pressure at the lips with it, in that ratio.
#pragma once

#include <algorithm>
#include <cmath>
#include <complex>
#include <cstddef>
#include <numbers>
#include <vector>

#include "instruments/didgeridoo/tongue_modes.hpp"
#include "models/air_conditions.hpp"
#include "models/bore_response.hpp"
#include "models/didgeridoo/air_flow.hpp"
#include "models/didgeridoo/lip_calibration.hpp"
#include "models/didgeridoo/playing.hpp"
#include "models/lip_settings.hpp"
#include "constants/turbulence.hpp"
#include "modules/exciters/lips/lip_valve.hpp"
#include "modules/exciters/turbulence/turbulence_noise.hpp"
#include "modules/propagation/air_density.hpp"
#include "modules/resonators/modal_response_player.hpp"

namespace grms::didgeridoo
{
class DidgeridooLoop
{
public:
    // a player and their tract, with no bore yet: silent until one is prepared
    DidgeridooLoop(const TongueModes& tongues, double sample_rate, const AirConditions& air = {},
                   AirFlow air_flow = AirFlow::turbulent)
        : tongues_(tongues), sample_rate_(sample_rate), density_(AirDensity::of(air)),
          turbulent_(air_flow == AirFlow::turbulent),
          turbulence_(turbulence::ASPIRATION_GAIN, turbulence::ASPIRATION_CRITICAL_REYNOLDS, density_, sample_rate)
    {
    }

    DidgeridooLoop(const BoreResponse& bore, const TongueModes& tongues, const LipCalibration& lips, double sample_rate,
                   const AirConditions& air = {}, AirFlow air_flow = AirFlow::turbulent)
        : DidgeridooLoop(tongues, sample_rate, air, air_flow)
    {
        prepare(bore, lips);
    }

    // room for a bore of `poles` free modes and for the tract, so that preparing them never allocates
    void reserve(std::size_t poles)
    {
        bore_.reserve(poles);
        radiated_.reserve(poles);
        lips_per_end_.reserve(poles);
        shape_tract(playing_);
    }

    // the player's lips tuned to this bore, everything at rest; what the player does is kept. Allocates nothing once
    // reserve() has made room for its modes (the audio thread)
    void prepare(const BoreResponse& bore, const LipCalibration& lips)
    {
        lips_ = tightened({lips.tuning * lips.resonance, lips.quality, lips.rest_area, lips.gain},
                          first_mode(bore) / lips.resonance);
        bore_.prepare(bore.input, sample_rate_);
        radiated_.prepare(bore.radiated, sample_rate_);
        lips_per_end_.resize(bore.input.poles.size());
        for (std::size_t n = 0; n < lips_per_end_.size(); ++n)
        {
            const std::complex<double> out = bore.radiated.residues[n];
            lips_per_end_[n] = out != 0.0 ? bore.input.residues[n] / out : 0.0;
        }
        shape_tract(playing_);
        valve_.prepare(tightened(lips_, playing_.tension), sample_rate_);
        bore_.silence();
        radiated_.silence();
        tract_.silence();
        valve_.silence();
        voice_phase_ = 0.0;
        flow_ = noise_ = mouth_ = bore_pressure_ = leaving_ = 0.0;
        prepared_ = true;
    }

    // a bore prepared: until then, silence
    bool prepared() const { return prepared_; }

    // what the player does from now on
    void play(const Playing& playing)
    {
        if (playing.tongue != playing_.tongue || playing.cheeks != playing_.cheeks)
            shape_tract(playing);
        if (playing.tension != playing_.tension)
            valve_.prepare(tightened(lips_, playing.tension), sample_rate_);
        playing_ = playing;
    }

    // the bore's first free mode (Hz), the lips tuned from it
    static double first_mode(const BoreResponse& bore)
    {
        return bore.input.poles.front().imag() / (2.0 * std::numbers::pi);
    }

    // how far the bore's second free mode stands over its first: where a toot aims
    static double second_to_first(const BoreResponse& bore)
    {
        return bore.input.poles[1].imag() / bore.input.poles[0].imag();
    }

    // one sample: the volume acceleration leaving the open end (m3/s2)
    double step()
    {
        if (!prepared_)
            return 0.0;
        double area = valve_.area();
        if (playing_.voice > 0.0)
        {
            voice_phase_ += playing_.voice / sample_rate_;
            voice_phase_ -= std::floor(voice_phase_);
            area *= 1.0 - playing_.voice_depth + playing_.voice_depth * folds();
        }
        // p_M - p_D + p_n = p_L - (Z_V + Z_D) U + p_n: what is known before this sample's flow, the turbulence's
        // pressure with it, and what the flow takes away
        noise_ = turbulent_ ? turbulence_.pressure(area) : 0.0;
        const double known = playing_.pressure - tract_.history() - bore_.history() + noise_;
        const double drop = tract_.gain() + bore_.gain();
        flow_ = bernoulli(area, known, drop);
        turbulence_.follow(flow_);
        mouth_ = playing_.pressure - tract_.push(flow_);
        bore_pressure_ = bore_.push(flow_);
        valve_.step(mouth_ - bore_pressure_);
        const double leaving = radiated_.push(flow_);
        const double acceleration = (leaving - leaving_) * sample_rate_;
        leaving_ = leaving;
        return acceleration;
    }

    double flow() const { return flow_; }                    // m3/s through the lips
    double noise_pressure() const { return noise_; }         // Pa of turbulence across the lips
    double area() const { return valve_.area(); }            // m2
    double opening() const { return valve_.opening(); }      // m2, negative while the lips are pressed together
    double mouth_pressure() const { return mouth_; }         // Pa
    double bore_pressure() const { return bore_pressure_; }  // Pa
    double leaving_flow() const { return leaving_; }         // m3/s out of the open end

    // free mode `n`'s flow out of the open end, complex (its real part m3/s); none before a bore is prepared
    std::complex<double> mode_flow(std::size_t n) const
    {
        return n < lips_per_end_.size() ? 2.0 * radiated_.state(n) : std::complex<double>{};
    }

    // a change of that flow from outside, its pressure at the lips changed with it, from the next sample
    void add_mode_flow(std::size_t n, std::complex<double> change)
    {
        if (n >= lips_per_end_.size())
            return;
        radiated_.add(n, 0.5 * change);
        bore_.add(n, 0.5 * change * lips_per_end_[n]);
    }

private:
    // the lips tightened by `ratio`: their natural frequency raised by it, their gain by its square (the tension law
    // above), as for a toot, and as a player tunes them to a bore whose first mode is `ratio` times higher
    static LipSettings tightened(const LipSettings& lips, double ratio)
    {
        return {lips.natural_frequency * ratio, lips.quality, lips.rest_area, lips.gain * ratio * ratio};
    }

    // the flow through `area` when the pressure across it is known - drop U: U^2 = (2 S^2 / rho)(known - drop U),
    // the root of the flow's sign
    double bernoulli(double area, double known, double drop) const
    {
        if (area <= 0.0)
            return 0.0;
        const double sign = known >= 0.0 ? 1.0 : -1.0;
        const double c = 2.0 * area * area / density_;
        const double half = 0.5 * c * drop;
        return sign * (-half + std::sqrt(half * half + c * std::fabs(known)));
    }

    // the folds' valve, closed a third of each cycle: <sin - x2> with x2 = -1/2, scaled to open fully at its top
    // ([F06] Eq. (28) leaves x2 free: a choice)
    double folds() const
    {
        const double s = std::sin(2.0 * std::numbers::pi * voice_phase_);
        return std::max(s - VOICE_CLOSURE, 0.0) / (1.0 - VOICE_CLOSURE);
    }

    // the tract where the tongue is; the low tongue's while the cheeks blow
    void shape_tract(const Playing& playing)
    {
        tongues_.at(playing.cheeks ? 0.0 : playing.tongue, shaped_);
        tract_.prepare(shaped_, sample_rate_);
    }

    static constexpr double VOICE_CLOSURE = -0.5;
    const TongueModes& tongues_;
    ModalResponse shaped_;
    LipSettings lips_;
    double sample_rate_;
    double density_;
    bool turbulent_;
    Playing playing_{};
    ModalResponsePlayer tract_, bore_, radiated_;
    std::vector<std::complex<double>> lips_per_end_; // each free mode's input residue over its transfer residue
    LipValve valve_;
    TurbulenceNoise turbulence_;
    double voice_phase_ = 0.0;
    bool prepared_ = false;
    double flow_ = 0.0, noise_ = 0.0, mouth_ = 0.0, bore_pressure_ = 0.0, leaving_ = 0.0;
};
} // namespace grms::didgeridoo
