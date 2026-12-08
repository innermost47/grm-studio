// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// The multipole radiation module is GRM Hand Pan v0.2.3's, bit for bit: the spacing of a disc's parts, and the
// factor of every order from a monopole to past a quadrupole, from a disc small against the wavelength to one whose
// parts radiate on their own.
#include <array>

#include "grm_hand_pan/core/radiation.hpp"
#include "modules/radiation/multipole_radiation.hpp"
#include "support/identical.hpp"
#include "support/test_report.hpp"

using namespace grms;

int main()
{
    test::TestReport report("reference_radiation");
    constexpr std::array<double, 4> RADII{0.02, 0.05, 0.09, 0.15};   // m
    constexpr std::array<int, 5> ORDERS{-1, 0, 1, 2, 3};
    constexpr int WAVENUMBERS = 12;                                   // kd from 0 to ~40

    test::Identical spacing, factor;
    for (const double radius : RADII)
    {
        spacing.compare(radiation::part_spacing(radius), grmh::part_spacing(radius));
        for (const int order : ORDERS)
            for (int i = 0; i < WAVENUMBERS; ++i)
            {
                const double kd = 40.0 * i / (WAVENUMBERS - 1);
                const double wavenumber = kd / grmh::part_spacing(radius);
                factor.compare(radiation::multipole_factor(order, wavenumber, radius),
                               grmh::radiation_factor(order, wavenumber, radius));
            }
    }
    spacing.expect(report, "the spacing of a disc's parts");
    factor.expect(report, "the radiation factor of every order, radius and wavenumber");
    return report.finish();
}
