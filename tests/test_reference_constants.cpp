// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// What the studio's modules share with GRM Hand Pan v0.2.3 is the same to the last bit: pi and ln 10 as each writes
// them, the air, the steel, the radiation of a neck, the finger and MIDI. Every bit-exact comparison of the modules
// rests on these.
#include <cmath>
#include <numbers>

#include "constants/acoustics.hpp"
#include "constants/air.hpp"
#include "constants/finger.hpp"
#include "constants/materials.hpp"
#include "constants/midi.hpp"
#include "grm.hpp"
#include "grm_hand_pan/constants/audio.hpp"
#include "grm_hand_pan/constants/core.hpp"
#include "grm_hand_pan/constants/player.hpp"
#include "grm_hand_pan/core/finger_contact.hpp"
#include "grm_hand_pan/models/core.hpp"
#include "support/identical.hpp"
#include "support/test_report.hpp"

using namespace grms;

namespace
{
void compare(test::Identical& same, const Measured& studio, const grmh::Measured& reference)
{
    same.compare(studio.value, reference.value);
    same.compare(studio.spread, reference.spread);
    same.compare(studio.sigma_dex(), reference.sigma_dex());
    same.compare(studio.low(), reference.low());
    same.compare(studio.high(), reference.high());
}
} // namespace

int main()
{
    test::TestReport report("reference_constants");

    test::Identical numbers;
    numbers.compare(std::numbers::pi, grmh::PI);
    numbers.compare(std::numbers::ln10, grm::LN10);
    numbers.compare(std::numbers::ln10, std::log(10.0));
    numbers.expect(report, "pi and ln 10");

    test::Identical air;
    air.compare(air::HEAT_CAPACITY_RATIO, grmh::GAMMA_AIR);
    air.compare(air::MOLAR_GAS_CONSTANT, grmh::R_GAS);
    air.compare(air::MOLAR_MASS, grmh::M_AIR);
    air.compare(air::STANDARD_PRESSURE, grmh::ATMOSPHERIC_PRESSURE);
    air.compare(air::ROOM_TEMPERATURE, grmh::ROOM_TEMPERATURE);
    air.expect(report, "the air");

    test::Identical steel;
    compare(steel, materials::STEEL_YOUNG_MODULUS, grmh::STEEL_YOUNG_MODULUS);
    compare(steel, materials::STEEL_POISSON_RATIO, grmh::STEEL_POISSON_RATIO);
    compare(steel, materials::STEEL_DENSITY, grmh::STEEL_DENSITY);
    steel.expect(report, "the steel, and its spreads as a network reads them");

    test::Identical neck;
    neck.compare(acoustics::NECK_RADIATION_FLANGED, grmh::NECK_RADIATION_FLANGED);
    neck.compare(acoustics::NECK_RADIATION_UNFLANGED, grmh::NECK_RADIATION_UNFLANGED);
    neck.expect(report, "the radiation of a neck");

    using namespace finger;
    test::Identical player;
    player.compare(MASS_MIN, grmh::FINGER_MASS_MIN);
    player.compare(MASS_MAX, grmh::FINGER_MASS_MAX);
    player.compare(PULP_CONTACT_MIN, grmh::PULP_CONTACT_MIN);
    player.compare(PULP_CONTACT_MAX, grmh::PULP_CONTACT_MAX);
    player.compare(PULP_FORCE_RATIO, grmh::PULP_FORCE_RATIO);
    player.compare(PULP_DEFLECTION_STEP_MIN, grmh::PULP_DEFLECTION_STEP_MIN);
    player.compare(PULP_DEFLECTION_STEP_MAX, grmh::PULP_DEFLECTION_STEP_MAX);
    player.compare(PULP_REFERENCE_FORCE, grmh::PULP_REFERENCE_FORCE);
    player.compare(PULP_DEFLECTION_AT_REFERENCE_FORCE, grmh::PULP_DEFLECTION_AT_REFERENCE_FORCE);
    player.compare(PULP_ENERGY_DISSIPATED.value, grmh::PULP_ENERGY_DISSIPATED);
    player.compare(PULP_ENERGY_DISSIPATED.sigma_dex(), grmh::PULP_ENERGY_DISSIPATED_SPREAD / grm::LN10);
    player.compare(TAP_VELOCITY.value, grmh::TAP_VELOCITY_REFERENCE);
    player.compare(TAP_VELOCITY.sigma_dex(), grmh::TAP_VELOCITY_REFERENCE_SPREAD / grm::LN10);
    player.compare(FORCE_MIN, grmh::FINGERTIP_FORCE_MIN);
    player.compare(FORCE_MAX, grmh::FINGERTIP_FORCE_MAX);
    player.compare(REST_FORCE, grmh::FINGER_REST_FORCE);
    player.compare(MIDI_VELOCITY_REFERENCE, grmh::MIDI_VELOCITY_REFERENCE);
    player.compare(MIDI_VELOCITY_STEPS_PER_DOUBLING, grmh::MIDI_VELOCITY_STEPS_PER_DOUBLING);
    player.compare(midi::VELOCITIES, grmh::MIDI_VELOCITIES);
    player.compare(IMPACT_POINTS, grmh::IMPACT_POINTS);
    player.compare(MAX_CONTACTS, grmh::FingerContacts::MAX_CONTACTS);
    player.expect(report, "the finger, its MIDI velocities and the size of its tables");
    return report.finish();
}
