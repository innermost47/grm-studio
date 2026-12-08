// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// What the studio's modules share with GRM Hand Pan v0.2.3 is the same to the last bit: pi and ln 10 as each writes
// them, the air, the steel, the radiation of a neck. Every bit-exact comparison of the modules rests on these.
#include <cmath>
#include <numbers>

#include "constants/acoustics.hpp"
#include "constants/air.hpp"
#include "constants/materials.hpp"
#include "grm.hpp"
#include "grm_hand_pan/constants/audio.hpp"
#include "grm_hand_pan/constants/core.hpp"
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
    return report.finish();
}
