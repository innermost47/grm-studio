// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// The noise of air through an opening [SS87]: white noise uniform in [-1/2, 1/2) and the same bits for a seed; the
// squared Reynolds number of Eq. (22); silence while the flow is laminar; above the critical number, a pressure
// of the density heard at 20 kHz in the band heard (below 10 kHz), the same at every sample rate; the flow beside it
// p_n / R_n, and into a load p_n / (R_n + Z).
#include <cmath>
#include <cstdint>
#include <numbers>
#include <string>
#include <vector>

#include "constants/turbulence.hpp"
#include "kit/biquad.hpp"
#include "kit/butterworth.hpp"
#include "kit/white_noise.hpp"
#include "modules/exciters/turbulence/turbulence_noise.hpp"
#include "support/sample_rates.hpp"
#include "support/test_report.hpp"

using namespace grms;

namespace
{
constexpr double DENSITY = 1.2;      // kg/m3
constexpr double AREA = 20.0e-6;     // m2, a glottis
constexpr double DRAWS = 200000.0;

void check_white_noise(test::TestReport& report)
{
    WhiteNoise a(7), b(7), c(8);
    double sum = 0.0, squares = 0.0, low = 1.0, high = -1.0;
    bool same = true, different = false;
    for (int i = 0; i < static_cast<int>(DRAWS); ++i)
    {
        const double x = a.next();
        same = same && x == b.next();
        different = different || x != c.next();
        sum += x;
        squares += x * x;
        low = std::min(low, x);
        high = std::max(high, x);
    }
    report.expect(same, "the same seed draws the same numbers");
    report.expect(different, "another seed draws others");
    report.expect(low >= -0.5 && high < 0.5, "every number in [-1/2, 1/2)");
    report.expect(std::fabs(sum / DRAWS) < 0.005, "their mean is zero");
    report.expect_near(squares / DRAWS, 1.0 / 12.0, 0.01, "their variance is a uniform's, 1/12");
}

// Eq. (22) is Re = rho v d / mu, the velocity U / S through a circle of the same area, d = 2 (S / pi)^1/2
void check_reynolds(test::TestReport& report)
{
    const double flow = 0.3e-3;
    const double velocity = flow / AREA;
    const double diameter = 2.0 * std::sqrt(AREA / std::numbers::pi);
    const double reynolds = DENSITY * velocity * diameter / turbulence::VISCOSITY;
    report.expect_near(TurbulenceNoise::reynolds_squared(flow, AREA, DENSITY), reynolds * reynolds, 1e-9,
                       "Re^2 of Eq. (22) is (rho v d / mu)^2");
}

// a noise fed a steady flow until its smoothing has settled
TurbulenceNoise settled(double flow, double sample_rate)
{
    TurbulenceNoise noise(turbulence::ASPIRATION_GAIN, turbulence::ASPIRATION_CRITICAL_REYNOLDS, DENSITY,
                          sample_rate, 3);
    for (int i = 0; i < static_cast<int>(sample_rate); ++i)
        noise.follow(flow);
    return noise;
}

// the flow whose Reynolds number through AREA is `reynolds`
double flow_at(double reynolds)
{
    return reynolds * turbulence::VISCOSITY * std::sqrt(std::numbers::pi * AREA) / (2.0 * DENSITY);
}

void check_threshold(test::TestReport& report)
{
    TurbulenceNoise laminar = settled(flow_at(0.99 * turbulence::ASPIRATION_CRITICAL_REYNOLDS), 48000.0);
    bool silent = true;
    for (int i = 0; i < 10000; ++i)
        silent = silent && laminar.pressure(AREA) == 0.0 && laminar.flow(AREA) == 0.0;
    report.expect(silent, "below the critical Reynolds number the flow is laminar: silence");
    TurbulenceNoise closed = settled(flow_at(3.0 * turbulence::ASPIRATION_CRITICAL_REYNOLDS), 48000.0);
    report.expect(closed.pressure(0.0) == 0.0, "a closed opening is silent");
}

// the sum of the squares of the band filter's impulse response: the share of a white variance it lets through
double band_energy(double sample_rate)
{
    const BiquadCoefficients band = butterworth::low_pass(turbulence::HEARD_BAND, sample_rate);
    Biquad first, second;
    double energy = 0.0;
    for (int n = 0; n < 100000; ++n)
    {
        const double h = second.process(band, first.process(band, n == 0 ? 1.0 : 0.0));
        energy += h * h;
    }
    return energy;
}

void check_turbulent(test::TestReport& report)
{
    const double reynolds = 2.0 * turbulence::ASPIRATION_CRITICAL_REYNOLDS;
    const double flow = flow_at(reynolds);
    const double excess = reynolds * reynolds -
                          turbulence::ASPIRATION_CRITICAL_REYNOLDS * turbulence::ASPIRATION_CRITICAL_REYNOLDS;
    const double heard = turbulence::ASPIRATION_GAIN * excess;
    double first_variance = 0.0;
    for (const double fs : test::SAMPLE_RATES)
    {
        TurbulenceNoise noise = settled(flow, fs);
        double squares = 0.0;
        bool beside = true;
        for (int i = 0; i < static_cast<int>(DRAWS); ++i)
        {
            TurbulenceNoise twin = noise;
            const double p = noise.pressure(AREA);
            const double u = twin.flow(AREA);
            beside = beside && std::fabs(u - p * 2.0 * AREA * AREA / (DENSITY * flow)) <= 1e-12 * std::fabs(u);
            squares += p * p;
        }
        const std::string at = " at " + std::to_string(static_cast<int>(fs)) + " Hz";
        report.expect(beside, "the flow beside it p_n / R_n, R_n = rho |U| / (2 S^2)" + at);
        TurbulenceNoise loaded = noise, unloaded = noise;
        const double load = 5.0e6; // Pa s/m3
        const double p = TurbulenceNoise(noise).pressure(AREA);
        const double resistance = DENSITY * flow / (2.0 * AREA * AREA);
        report.expect(std::fabs(loaded.flow(AREA, load) - p / (resistance + load)) <= 1e-12 * std::fabs(p / load) &&
                          std::fabs(unloaded.flow(AREA) - p / resistance) <= 1e-12 * std::fabs(p / resistance),
                      "into a load Z, the flow p_n / (R_n + Z)" + at);
        // white numbers of the density heard at 20 kHz, (g (Re^2 - Re_crit^2))^2 / 12 over 10 kHz, kept below 10 kHz
        const double variance = squares / DRAWS;
        const double density = heard * heard / 12.0 / turbulence::HEARD_BAND;
        report.expect_near(variance, density * (fs / 2.0) * band_energy(fs), 0.02,
                           "the density heard at 20 kHz, in the band heard" + at);
        if (first_variance == 0.0)
            first_variance = variance;
        report.expect_near(variance, first_variance, 0.1, "the same noise whatever the rate" + at);
    }
}
} // namespace

int main()
{
    test::TestReport report("turbulence_noise");
    check_white_noise(report);
    check_reynolds(report);
    check_threshold(report);
    check_turbulent(report);
    return report.finish();
}
