// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// The turbulence of air through an opening (constants/turbulence.hpp): a pressure source
// p_n = g u (Re^2 - Re_crit^2) when Re > Re_crit, u uniform in [-1/2, 1/2] [SS87] Eq. (19), with
// Re^2 = 4 rho^2 U^2 / (pi mu^2 S) Eq. (22) from the flow U smoothed Eq. (23): in series with the pressure across
// the opening, Eq. (19) substituted into Eq. (1), or as the flow it drives through its resistance
// R_n = rho |U| / (2 S^2) Eq. (24) and a load, u_n = p_n / (R_n + Z): with no load, the short-circuit flow set beside
// the opening [SS87] Fig. 5(b). Below the
// critical number the flow is laminar and silent; above it the noise grows as the opening's flow does, so that a
// valve that opens and closes breathes in pulses. The noise keeps the spectral density it was heard with, in the band
// it was heard in (constants/turbulence.hpp).
#pragma once

#include <array>
#include <cmath>
#include <cstdint>
#include <numbers>

#include "constants/turbulence.hpp"
#include "kit/biquad.hpp"
#include "kit/butterworth.hpp"
#include "kit/white_noise.hpp"

namespace grms
{
class TurbulenceNoise
{
public:
    TurbulenceNoise(double gain, double critical_reynolds, double density, double sample_rate,
                    std::uint64_t seed = 0)
        : gain_(gain * std::sqrt(sample_rate / turbulence::REFERENCE_RATE)),
          critical_squared_(critical_reynolds * critical_reynolds), density_(density),
          smoothing_(1.0 - std::exp(-2.0 * std::numbers::pi * turbulence::SMOOTHING_CUTOFF / sample_rate)),
          band_(butterworth::low_pass(turbulence::HEARD_BAND, sample_rate)), noise_(seed)
    {
    }

    // Re^2 of a flow (m3/s) through an opening (m2) [SS87] Eq. (22)
    static double reynolds_squared(double flow, double area, double density)
    {
        const double mu = turbulence::VISCOSITY;
        return 4.0 * density * density * flow * flow / (std::numbers::pi * mu * mu * area);
    }

    // this sample's noise pressure (Pa) through `area` (m2), from the flow smoothed so far
    double pressure(double area)
    {
        const double excess = area > 0.0 ? reynolds_squared(smoothed_, area, density_) - critical_squared_ : 0.0;
        double draw = noise_.next();
        for (Biquad& section : band_sections_)
            draw = section.process(band_, draw);
        return excess > 0.0 ? gain_ * draw * excess : 0.0;
    }

    // this sample's noise flow (m3/s) through `area` into `load` (Pa s/m3): p_n / (R_n + Z), the short-circuit flow
    // with no load
    double flow(double area, double load = 0.0)
    {
        const double p = pressure(area);
        return p == 0.0 ? 0.0 : p / (density_ * std::fabs(smoothed_) / (2.0 * area * area) + load);
    }

    // the flow that went through the opening this sample, smoothed for the next
    void follow(double flow) { smoothed_ += (flow - smoothed_) * smoothing_; }

    double smoothed_flow() const { return smoothed_; }

private:
    double gain_;
    double critical_squared_;
    double density_;
    double smoothing_;
    BiquadCoefficients band_;
    std::array<Biquad, 2> band_sections_;
    WhiteNoise noise_;
    double smoothed_ = 0.0;
};
} // namespace grms
