// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// How much of a mode's volume velocity reaches the listener. A disc of radius a vibrating in a mode with n nodal
// diameters is 2^n parts of equal area moving in opposite phases: a monopole (n = 0), a dipole of two half discs
// (n = 1), a lateral quadrupole of four quarter discs (n = 2) [KF00]. The centroids of two neighbouring parts are
// 8a / (3 pi) apart (the centroid of a half or quarter disc lies 4a / (3 pi) from its straight edges). Their sum,
// averaged in energy over all directions, against a monopole of the whole disc: 1 for a monopole, (kd)^n times a
// geometric factor while the disc is small against the wavelength, 1 / sqrt(2^n) when its parts radiate on their own.
//   [KF00]  L. E. Kinsler, A. R. Frey et al., "Fundamentals of Acoustics", 4th ed. (2000).
#pragma once

#include <cmath>
#include <numbers>

#include "constants/acoustics.hpp"

namespace grms::radiation
{
// the distance between the centroids of two neighbouring parts of a disc of radius `radius`
inline double part_spacing(double radius) { return 8.0 * radius / (3.0 * std::numbers::pi); }

// the pressure a mode of `multipole_order` radiates, over that of a monopole of the same disc, at wavenumber
// k = 2 pi f / c, for a disc of radius `radius`: the rms of the parts' sum over the sphere
inline double multipole_factor(int multipole_order, double wavenumber, double radius)
{
    using acoustics::RADIATION_PHI_STEPS;
    using acoustics::RADIATION_THETA_STEPS;
    constexpr double pi = std::numbers::pi;
    if (multipole_order <= 0)
        return 1.0;
    const double d = part_spacing(radius);
    const int parts = multipole_order == 1 ? 2 : 4;
    double energy = 0.0, weights = 0.0;
    for (int i = 0; i < RADIATION_THETA_STEPS; ++i)
    {
        const double theta = pi * (i + 0.5) / RADIATION_THETA_STEPS, w = std::sin(theta); // solid angle weight
        for (int j = 0; j < RADIATION_PHI_STEPS; ++j)
        {
            const double phi = 2.0 * pi * (j + 0.5) / RADIATION_PHI_STEPS;
            const double ux = std::sin(theta) * std::cos(phi), uy = std::sin(theta) * std::sin(phi);
            // the parts at (+-d/2) on x (dipole), or (+-d/2, +-d/2) with alternating signs (quadrupole)
            const double sx = 2.0 * std::sin(0.5 * wavenumber * d * ux);
            const double sy = multipole_order == 1 ? 1.0 : 2.0 * std::sin(0.5 * wavenumber * d * uy);
            const double sum = sx * sy; // |sum of the parts' phases|
            energy += w * sum * sum;
            weights += w;
        }
    }
    return std::sqrt(energy / weights) / parts;
}
} // namespace grms::radiation
