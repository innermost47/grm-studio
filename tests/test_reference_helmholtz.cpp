// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// The Helmholtz modules are GRM Hand Pan v0.2.3's cavity, bit for bit: the network, given the hand pan's vessel, at
// both its measured resonances and at several temperatures; the resonator, driven by noise, set again while it rings,
// and silenced.
#include <array>

#include "constants/acoustics.hpp"
#include "grm_hand_pan/core/cavity_network.hpp"
#include "grm_hand_pan/core/cavity_resonator.hpp"
#include "modules/resonators/helmholtz_network.hpp"
#include "modules/resonators/helmholtz_resonator.hpp"
#include "support/identical.hpp"
#include "support/sample_rates.hpp"
#include "support/signals.hpp"
#include "support/test_report.hpp"

using namespace grms;

namespace
{
// the hand pan's vessel, as v0.2.3 publishes it (its constants move to the studio with the instrument)
HelmholtzVessel hang_vessel()
{
    return {{grmh::DING_SHELL_DIAMETER, grmh::MEASURED_DIMENSION_SPREAD},
            {grmh::HANG_HEIGHT, grmh::MEASURED_DIMENSION_SPREAD},
            grmh::CAVITY_SHAPE_CONES,
            grmh::CAVITY_SHAPE_ELLIPSOIDS,
            acoustics::NECK_RADIATION_FLANGED,
            acoustics::NECK_RADIATION_UNFLANGED};
}

void compare(test::Identical& same, const Measured& studio, const grmh::Measured& reference)
{
    same.compare(studio.value, reference.value);
    same.compare(studio.spread, reference.spread);
}

void compare(test::Identical& same, const HelmholtzCavity& studio, const grmh::Cavity& reference)
{
    compare(same, studio.frequency, reference.frequency);
    compare(same, studio.t60, reference.t60);
    compare(same, studio.quality_factor, reference.quality_factor);
    compare(same, studio.volume, reference.volume);
    compare(same, studio.neck_conductance, reference.neck_conductance);
    same.compare(studio.speed_of_sound, reference.speed_of_sound);
}
} // namespace

int main()
{
    test::TestReport report("reference_helmholtz");
    constexpr std::array<double, 3> TEMPERATURES{273.15, 293.15, 308.15}; // K: 0, 20, 35 degrees C
    const std::array<grmh::Measured, 2> resonances{grmh::CAVITY_RESONANCE_INTEGRAL_HANG,
                                                   grmh::CAVITY_RESONANCE_ON_LAP};

    test::Identical network;
    for (const grmh::Measured& resonance : resonances)
    {
        const Measured measured{resonance.value, resonance.spread};
        compare(network, solve_helmholtz(hang_vessel(), measured), grmh::solve_cavity(resonance));
        for (const double temperature : TEMPERATURES)
            compare(network, solve_helmholtz(hang_vessel(), measured, temperature),
                    grmh::solve_cavity(resonance, temperature));
    }
    network.expect(report, "the cavity solved free and on the lap, at every temperature");

    const grmh::Cavity free = grmh::solve_cavity(resonances[0]), lap = grmh::solve_cavity(resonances[1]);
    const std::vector<double> walls = test::noise(8192, 11);
    test::Identical plug;
    for (const double rate : test::SAMPLE_RATES)
    {
        HelmholtzResonator resonator;
        grmh::CavityResonator reference;
        for (const grmh::Cavity* cavity : {&free, &lap})
        {
            // set again while it rings: the state carries over
            resonator.set(cavity->frequency.value, cavity->quality_factor.value, rate);
            reference.set(cavity->frequency.value, cavity->quality_factor.value, rate);
            for (const double volume_velocity : walls)
                plug.compare(resonator.step(1e-4 * volume_velocity), reference.step(1e-4 * volume_velocity));
        }
        resonator.silence();
        reference.silence();
        for (int n = 0; n < 64; ++n)
            plug.compare(resonator.step(0.0), reference.step(0.0));
    }
    plug.expect(report, "the plug's volume acceleration, set again while ringing, then silenced");
    return report.finish();
}
