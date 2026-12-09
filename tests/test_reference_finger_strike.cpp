// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// The finger's strike and its impact are GRM Hand Pan v0.2.3's, bit for bit: the fingertip velocity of every MIDI
// velocity, the strike network at each of them and beyond, the impact followed in time on the pulp, its impulse, and
// its spectrum, plain and averaged over the contact's uncertainty.
#include <array>
#include <cstddef>

#include "grm_hand_pan/core/pulp_impact.hpp"
#include "grm_hand_pan/core/strike_network.hpp"
#include "grm_hand_pan/core/strike_table.hpp"
#include "modules/exciters/finger/finger_tables.hpp"
#include "modules/exciters/finger/pulp_impact.hpp"
#include "modules/exciters/finger/strike_network.hpp"
#include "support/identical.hpp"
#include "support/test_report.hpp"

using namespace grms;

namespace
{
void compare(test::Identical& same, const Measured& studio, const grmh::Measured& reference)
{
    same.compare(studio.value, reference.value);
    same.compare(studio.spread, reference.spread);
}

void compare(test::Identical& same, const FingerStrike& studio, const grmh::Strike& reference)
{
    same.compare(studio.velocity, reference.velocity);
    compare(same, studio.contact_time, reference.contact_time);
    compare(same, studio.impulse, reference.impulse);
    compare(same, studio.peak_force, reference.peak_force);
    compare(same, studio.pulp_stiffness, reference.pulp_stiffness);
    compare(same, studio.restitution, reference.restitution);
    compare(same, studio.pulp_hardening, reference.pulp_hardening);
}

void compare(test::Identical& same, const FingerImpact& studio, const grmh::Impact& reference)
{
    same.compare(studio.duration, reference.duration);
    same.compare(studio.peak_force, reference.peak_force);
    for (std::size_t i = 0; i < studio.force.size(); ++i)
        same.compare(studio.force[i], reference.force[i]);
}
} // namespace

int main()
{
    test::TestReport report("reference_finger_strike");
    const auto& strikes = FingerTables::strikes();
    const auto& impacts = FingerTables::impacts();
    const auto& reference_strikes = grmh::strike_table();
    const auto& reference_impacts = grmh::impact_table();

    test::Identical velocities, table, beyond, impact, impulse;
    for (int velocity = 1; velocity < midi::VELOCITIES; ++velocity)
    {
        const auto v = static_cast<std::size_t>(velocity);
        velocities.compare(FingerTables::fingertip_velocity(velocity), grmh::fingertip_velocity(velocity));
        compare(table, strikes[v], reference_strikes[v]);
        compare(impact, impacts[v], reference_impacts[v]);
        impulse.compare(PulpImpact::impulse(impacts[v]), grmh::PulpImpact::impulse(reference_impacts[v]));
    }
    // a silent strike, as both tables leave it
    compare(table, strikes[0], reference_strikes[0]);
    compare(impact, impacts[0], reference_impacts[0]);
    for (const double velocity : {0.02, 0.3, 2.5, 4.0}) // m/s, below and above what MIDI plays
        compare(beyond, FingerStrikeNetwork::solve(velocity), grmh::solve_strike(velocity));
    velocities.expect(report, "the fingertip velocity of every MIDI velocity");
    table.expect(report, "the strike of every MIDI velocity");
    beyond.expect(report, "strikes slower and faster than MIDI plays");
    impact.expect(report, "the impact of every MIDI velocity, followed in time");
    impulse.expect(report, "the impulse of every impact");

    test::Identical scale;
    for (const double hardening : {500.0, 2390.0, 3000.0, 4077.0, 9000.0})
        scale.compare(PulpImpact::pulp_scale(hardening), grmh::PulpImpact::pulp_scale(hardening));
    scale.expect(report, "the pulp's law at every hardening");

    constexpr std::array<double, 6> FREQUENCIES{0.0, 74.0, 293.7, 1000.0, 4000.0, 12000.0}; // Hz
    test::Identical spectrum, expected;
    for (const std::size_t v : {std::size_t{1}, std::size_t{40}, std::size_t{64}, std::size_t{100}, std::size_t{127}})
        for (const double frequency : FREQUENCIES)
        {
            for (const double stretch : {0.7, 1.0, 1.4})
                spectrum.compare(PulpImpact::spectrum(impacts[v], frequency, stretch),
                                 grmh::PulpImpact::spectrum(reference_impacts[v], frequency, stretch));
            const double spread = strikes[v].contact_time.spread;
            expected.compare(PulpImpact::expected_spectrum(impacts[v], frequency, spread),
                             grmh::PulpImpact::expected_spectrum(reference_impacts[v], frequency, spread));
        }
    spectrum.expect(report, "the impact's spectrum, stretched and not");
    expected.expect(report, "the spectrum averaged over the contact's uncertainty");
    return report.finish();
}
