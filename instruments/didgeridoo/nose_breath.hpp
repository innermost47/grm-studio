// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// The breath a didgeridoo player draws through the nose while the cheeks blow (circular breathing [W24]): what the
// lungs gave the lips since the last breath, drawn back in INHALATION [T06], the flow rising and falling as a half
// sine, shared by the two nasal valves (constants/didgeridoo/player.hpp, the middle of [KF22]'s range, a choice).
// Above their critical Reynolds number each valve's air is turbulent (modules/exciters/turbulence/
// turbulence_noise.hpp: a jet into a duct, the aspiration's constants, as the lips'). Its noise drives the passages
// on either side of the valve, each taken as a duct of the valve's area that sends nothing back, rho c / S: the
// nose's own resonances are not modelled, no source read measures them (a choice). The flow at the nostrils, the
// breath drawn in and its noise, gives the volume acceleration a listener hears from the nose.
#pragma once

#include <array>
#include <cmath>
#include <numbers>

#include "constants/didgeridoo/player.hpp"
#include "constants/turbulence.hpp"
#include "models/air_conditions.hpp"
#include "modules/propagation/air_density.hpp"
#include "modules/propagation/sound_speed.hpp"
#include "modules/exciters/turbulence/turbulence_noise.hpp"

namespace grms::didgeridoo
{
class NoseBreath
{
public:
    static constexpr double VALVE_AREA = 0.5 * (NASAL_VALVE_AREAS.low + NASAL_VALVE_AREAS.high); // m2, each side

    NoseBreath(double sample_rate, const AirConditions& air = {})
        : sample_rate_(sample_rate),
          load_(2.0 * AirDensity::of(air) * SoundSpeed::of(air) / VALVE_AREA),
          valves_{TurbulenceNoise(turbulence::ASPIRATION_GAIN, turbulence::ASPIRATION_CRITICAL_REYNOLDS,
                                  AirDensity::of(air), sample_rate, LEFT_SEED),
                  TurbulenceNoise(turbulence::ASPIRATION_GAIN, turbulence::ASPIRATION_CRITICAL_REYNOLDS,
                                  AirDensity::of(air), sample_rate, RIGHT_SEED)}
    {
    }

    // one sample: the flow the lips let out (m3/s), whether the player breathes in; the volume acceleration at the
    // nostrils (m3/s2, outward)
    double step(double blown, bool breathing_in)
    {
        if (breathing_in && !breathing_in_)
        {
            drawing_ = owed_;
            owed_ = 0.0;
            since_ = 0.0;
        }
        breathing_in_ = breathing_in;
        owed_ += blown / sample_rate_;
        inhaled_ = 0.0;
        if (since_ < INHALATION && drawing_ > 0.0)
        {
            inhaled_ = drawing_ * std::numbers::pi / (2.0 * INHALATION) * std::sin(std::numbers::pi * since_ / INHALATION);
            since_ += 1.0 / sample_rate_;
        }
        double outward = -inhaled_;
        for (TurbulenceNoise& valve : valves_)
        {
            outward += valve.flow(VALVE_AREA, load_);
            valve.follow(inhaled_ / 2.0);
        }
        const double acceleration = (outward - previous_) * sample_rate_;
        previous_ = outward;
        return acceleration;
    }

    double inhaled_flow() const { return inhaled_; } // m3/s drawn in now

private:
    static constexpr std::uint64_t LEFT_SEED = 11, RIGHT_SEED = 12;
    double sample_rate_;
    double load_; // Pa s/m3, the passages before and after a valve
    std::array<TurbulenceNoise, 2> valves_;
    bool breathing_in_ = false;
    double owed_ = 0.0, drawing_ = 0.0, since_ = INHALATION, inhaled_ = 0.0, previous_ = 0.0;
};
} // namespace grms::didgeridoo
