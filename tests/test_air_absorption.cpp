// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// The air's absorption against [BASS95]: its worked example (1 kHz, 20 degrees C, 10 %, 0.5 atm: 1.078 dB/100 m, as
// printed, to its last digit) and its scaling (alpha / ps depends only on f / ps and hr / ps).
#include <cmath>
#include <string>

#include "constants/air.hpp"
#include "models/air_conditions.hpp"
#include "modules/propagation/air_absorption.hpp"
#include "support/test_report.hpp"

using namespace grms;

int main()
{
    test::TestReport report("air_absorption");

    const AirConditions example{293.15, 10.0, 0.5 * air::STANDARD_PRESSURE};
    const double per_100_m = 100.0 * AirAbsorption::decibels_per_metre(1000.0, example);
    report.expect(std::fabs(per_100_m - 1.078) <= 0.0005, "the worked example of [BASS95]: 1.078 dB/100 m (got " +
                                                               std::to_string(per_100_m) + ")");

    bool scaled = true;
    for (const double atm : {0.5, 0.7, 1.3})
        for (const double f : {100.0, 1000.0, 8000.0})
            for (const double humidity : {10.0, 40.0})
            {
                const AirConditions at_pressure{283.15, humidity, atm * air::STANDARD_PRESSURE};
                const AirConditions at_one_atm{283.15, humidity / atm, air::STANDARD_PRESSURE};
                const double lhs = AirAbsorption::nepers_per_metre(f, at_pressure) / atm;
                const double rhs = AirAbsorption::nepers_per_metre(f / atm, at_one_atm);
                scaled = scaled && std::fabs(lhs / rhs - 1.0) < 1e-12;
            }
    report.expect(scaled, "alpha / ps is a function of f / ps and hr / ps only (the scaling of Eqs. (3)-(6))");

    report.expect_near(AirAbsorption::amplitude_after(10.0, 4000.0, AirConditions{}),
                       std::pow(10.0, -10.0 * AirAbsorption::decibels_per_metre(4000.0, AirConditions{}) / 20.0), 1e-12,
                       "the amplitude after a distance is its decibels, applied");
    return report.finish();
}
