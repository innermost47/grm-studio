// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// The attenuation coefficient of a pure tone in air [BASS95] (constants/air_absorption.hpp): the pressure amplitude
// falls as exp(-alpha d) over a distance d. Frequencies, humidity and the coefficient are scaled by the atmospheric
// pressure, as the paper writes them.
#pragma once

#include <cmath>
#include <numbers>

#include "constants/air.hpp"
#include "constants/air_absorption.hpp"
#include "models/air_conditions.hpp"

namespace grms
{
class AirAbsorption
{
public:
    // alpha, in nepers per metre, at `frequency` (Hz)
    static double nepers_per_metre(double frequency, const AirConditions& conditions)
    {
        using namespace air_absorption;
        const double atm = conditions.pressure / air::STANDARD_PRESSURE; // ps / ps0
        const double t = conditions.temperature / REFERENCE_TEMPERATURE;   // T / T0
        const double saturation =
            std::pow(10.0, SATURATION_A * std::pow(TRIPLE_POINT / conditions.temperature, SATURATION_B) + SATURATION_C);
        const double h = conditions.relative_humidity * saturation / atm; // Eq. (6), molar concentration of water vapour, %

        const double oxygen = OXYGEN_DRY + OXYGEN_HUMID * h * (OXYGEN_NUMERATOR + h) / (OXYGEN_DENOMINATOR + h);
        const double nitrogen =
            std::pow(t, -0.5) * (NITROGEN_DRY + NITROGEN_HUMID * h * std::exp(NITROGEN_EXPONENT * (std::cbrt(1.0 / t) - 1.0)));
        const double f = frequency / atm; // Hz/atm
        const double per_atm =
            f * f *
            (CLASSICAL * std::sqrt(t) +
             std::pow(t, -2.5) * (OXYGEN_STRENGTH * std::exp(-OXYGEN_TEMPERATURE / conditions.temperature) /
                                      (oxygen + f * f / oxygen) +
                                  NITROGEN_STRENGTH * std::exp(-NITROGEN_TEMPERATURE / conditions.temperature) /
                                      (nitrogen + f * f / nitrogen))); // Eq. (3), Np/(m atm)
        return atm * per_atm;
    }

    // the same in decibels per metre: 20 log10(e) alpha
    static double decibels_per_metre(double frequency, const AirConditions& conditions)
    {
        return 20.0 * std::numbers::log10e * nepers_per_metre(frequency, conditions);
    }

    // what is left of a pure tone's amplitude after `distance` metres
    static double amplitude_after(double distance, double frequency, const AirConditions& conditions)
    {
        return std::exp(-nepers_per_metre(frequency, conditions) * distance);
    }
};
} // namespace grms
