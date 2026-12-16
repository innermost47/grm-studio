// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// An air column at one frequency [F06] section II C: each segment a cylinder (Eq. (3)) or a truncated cone (Eq. (5)),
// its walls losing as k = w / c - j alpha (Eq. (4), alpha taken at the mean diameter of pieces of at most 2 cm), the segments chained,
// the open end loaded by its radiation (Eq. (6)). What the player's lips meet (the input impedance) and what leaves the
// open end (the transfer to its flow, Eq. (26)). The convention is [F06]'s: time as exp(j w t).
#pragma once

#include <cmath>
#include <complex>
#include <numbers>
#include <utility>

#include "constants/air_columns.hpp"
#include "models/air_conditions.hpp"
#include "models/bore_profile.hpp"
#include "models/two_port.hpp"
#include "modules/propagation/air_density.hpp"
#include "modules/propagation/sound_speed.hpp"
#include "modules/radiation/open_end_radiation.hpp"

namespace grms
{
class BoreImpedance
{
public:
    using Complex = std::complex<double>;

    explicit BoreImpedance(BoreProfile profile, const AirConditions& air = {})
        : profile_(std::move(profile)), rho_c_(AirDensity::of(air) * SoundSpeed::of(air)), c_(SoundSpeed::of(air))
    {
    }

    // the whole column, entry to open end, at `omega` (rad/s; complex where a free mode is sought, its imaginary part
    // the mode's decay rate)
    TwoPort transfer(Complex omega) const
    {
        TwoPort chain{1.0, 0.0, 0.0, 1.0};
        for (const BoreSegment& segment : profile_.segments)
        {
            // a cone's walls lose more where it is narrow: taken piece by piece (a cylinder is one piece)
            const bool cylinder = is_cylinder(segment);
            const int pieces = cylinder ? 1 : static_cast<int>(std::ceil(segment.length / air_columns::LOSS_PIECE));
            const double step = (segment.exit_diameter - segment.entry_diameter) / pieces;
            for (int i = 0; i < pieces; ++i)
                chain = chained(chain, of({segment.length / pieces, segment.entry_diameter + step * i,
                                           segment.entry_diameter + step * (i + 1)},
                                          omega));
        }
        return chain;
    }

    // the input impedance at the player's end, the open end radiating (Pa s/m3)
    Complex input(Complex omega) const { return input(transfer(omega), radiation(omega)); }

    // the flow leaving the open end for a unit flow entering: U2 / U1 = Z21 / (Z22 + Z_R) [F06] Eq. (26)
    Complex radiated_flow(Complex omega) const { return 1.0 / free(omega); }

    // c Z_R + d: zero at the column's free modes, where it rings with nothing driving it (the poles of its input
    // impedance and of its transfer alike)
    Complex free(Complex omega) const
    {
        const TwoPort t = transfer(omega);
        return t.c * radiation(omega) + t.d;
    }

    // the input impedance of a column with the open end loaded by `load`
    static Complex input(const TwoPort& t, Complex load) { return (t.a * load + t.b) / (t.c * load + t.d); }

    // the radiation impedance at the open end
    Complex radiation(Complex omega) const
    {
        return OpenEndRadiation::of(omega, profile_.segments.back().exit_diameter);
    }

    // one piece as a transfer matrix (its losses at its mean diameter), from its impedance coefficients:
    // p1 = Z11 U1 - Z12 U2, p2 = Z21 U1 - Z22 U2 [F06] Eqs. (24)-(25)
    TwoPort of(const BoreSegment& segment, Complex omega) const
    {
        const double d1 = segment.entry_diameter, d2 = segment.exit_diameter, length = segment.length;
        const double mean = 0.5 * (d1 + d2);
        const Complex k = omega / c_ - J * (air_columns::WALL_LOSS_SCALE * profile_.wall_loss / mean) * std::sqrt(omega);
        const Complex kl = k * length;
        const double scale = 4.0 * rho_c_ / std::numbers::pi;
        Complex z11, z22, z12;
        if (is_cylinder(segment))
        {
            // [F06] Eq. (3)
            const Complex z0 = scale / (mean * mean);
            z11 = z22 = -J * z0 / std::tan(kl);
            z12 = -J * z0 / std::sin(kl);
        }
        else
        {
            // [F06] Eq. (5), x1 and x2 the distances of the ends from the cone's apex, measured towards the open
            // end. Its theta_i are taken as -arctan(k x_i): with that sign Eq. (5) is what spherical waves give
            // between the two ends, and its open input impedance peaks at Eq. (1)'s roots (test_bore_impedance)
            const double x1 = d1 * length / (d2 - d1), x2 = x1 + length;
            const Complex theta1 = -std::atan(k * x1), theta2 = -std::atan(k * x2);
            const Complex shared = std::sin(kl + theta2 - theta1);
            z11 = -J * scale / (d1 * d1) * std::sin(kl + theta2) * std::sin(theta1) / shared;
            z22 = J * scale / (d2 * d2) * std::sin(kl - theta1) * std::sin(theta2) / shared;
            z12 = -J * scale / (d1 * d2) * std::sin(theta1) * std::sin(theta2) / shared;
        }
        return {z11 / z12, (z11 * z22 - z12 * z12) / z12, 1.0 / z12, z22 / z12};
    }

    const BoreProfile& profile() const { return profile_; }

private:
    static constexpr Complex J{0.0, 1.0};
    // two diameters closer than this, relative to their mean, make a cylinder
    static constexpr double CYLINDER_TOLERANCE = 1e-9;

    static bool is_cylinder(const BoreSegment& segment)
    {
        const double d1 = segment.entry_diameter, d2 = segment.exit_diameter;
        return std::fabs(d2 - d1) <= CYLINDER_TOLERANCE * 0.5 * (d1 + d2);
    }

    static TwoPort chained(const TwoPort& m, const TwoPort& n)
    {
        return {m.a * n.a + m.b * n.c, m.a * n.b + m.b * n.d, m.c * n.a + m.d * n.c, m.c * n.b + m.d * n.d};
    }

    BoreProfile profile_;
    double rho_c_;
    double c_;
};
} // namespace grms
