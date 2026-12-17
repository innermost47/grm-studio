// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// The breath drawn through the nose during circular breathing: what the lips let out since the last breath drawn
// back in INHALATION [T06], none of it lost; nothing heard until the player breathes in; the air through the nasal
// valves [KF22] turbulent at its peak, its noise driving the passages on either side of a valve, the same at every
// sample rate.
#include <cmath>
#include <numbers>
#include <string>

#include "constants/didgeridoo/player.hpp"
#include "constants/turbulence.hpp"
#include "instruments/didgeridoo/nose_breath.hpp"
#include "models/air_conditions.hpp"
#include "modules/exciters/turbulence/turbulence_noise.hpp"
#include "modules/propagation/air_density.hpp"
#include "support/sample_rates.hpp"
#include "support/test_report.hpp"

using namespace grms;
using namespace grms::didgeridoo;

namespace
{
constexpr double BLOWN = 0.16e-3; // m3/s, a drone's mean flow (tests/test_didgeridoo_loop.cpp)
constexpr double BLOWING = 1.8;   // s, between two breaths

struct Breath
{
    double drawn = 0.0;  // m3 drawn in
    double peak = 0.0;   // m3/s, the most drawn at once
    double heard = 0.0;  // the sum of the squared volume accelerations while breathing in
    bool silent = true;  // nothing heard before the breath
};

Breath breathe(double sample_rate)
{
    NoseBreath nose(sample_rate);
    Breath breath;
    const auto blowing = static_cast<int>(BLOWING * sample_rate);
    const auto inhaling = static_cast<int>(INHALATION * sample_rate) + 2;
    for (int i = 0; i < blowing; ++i)
        breath.silent = breath.silent && nose.step(BLOWN, false) == 0.0;
    for (int i = 0; i < inhaling; ++i)
    {
        const double acceleration = nose.step(0.0, true);
        breath.drawn += nose.inhaled_flow() / sample_rate;
        breath.peak = std::max(breath.peak, nose.inhaled_flow());
        breath.heard += acceleration * acceleration / sample_rate;
    }
    return breath;
}
} // namespace

int main()
{
    test::TestReport report("nose_breath");
    const double density = AirDensity::of(AirConditions{});
    double first_heard = 0.0;
    for (const double fs : test::SAMPLE_RATES)
    {
        const std::string at = " at " + std::to_string(static_cast<int>(fs)) + " Hz";
        const Breath breath = breathe(fs);
        report.expect(breath.silent, "nothing heard from the nose before the breath" + at);
        report.expect_near(breath.drawn, BLOWN * BLOWING, 0.001, "what the lips let out drawn back in" + at);
        report.expect_near(breath.peak, BLOWN * BLOWING * std::numbers::pi / (2.0 * INHALATION), 0.001,
                           "the flow a half sine over the inhalation [T06]" + at);
        const double per_valve = breath.peak / 2.0;
        report.expect(TurbulenceNoise::reynolds_squared(per_valve, NoseBreath::VALVE_AREA, density) >
                          turbulence::ASPIRATION_CRITICAL_REYNOLDS * turbulence::ASPIRATION_CRITICAL_REYNOLDS,
                      "the air through each nasal valve turbulent at its peak" + at);
        if (first_heard == 0.0)
            first_heard = breath.heard;
        report.expect_near(breath.heard, first_heard, 0.05, "the sniff heard the same at every rate" + at);
    }
    return report.finish();
}
