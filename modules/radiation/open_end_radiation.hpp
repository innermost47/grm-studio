// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// The radiation impedance of a duct's open end [F06] Eq. (6) (constants/air_columns.hpp): a resistance growing as w^2
// and an inertance when the end is small against the wavelength, rho c / A2 when it is large. [F06] gives only these
// two limits; between them the resistance is the harmonic mean of both, and the inertance fades as the resistance
// reaches its limit (a choice, exact at both ends).
#pragma once

#include <complex>

#include "constants/air_columns.hpp"

namespace grms
{
class OpenEndRadiation
{
public:
    // Pa s/m3, at `omega` (rad/s), for an open end of `diameter` (m)
    static std::complex<double> of(double omega, double diameter)
    {
        using namespace air_columns;
        const double low = RADIATION_RESISTANCE * omega * omega;
        const double high = RADIATION_HIGH / (diameter * diameter);
        const double share = high / (low + high);
        return {low * share, RADIATION_INERTANCE * omega / diameter * share};
    }
};
} // namespace grms
