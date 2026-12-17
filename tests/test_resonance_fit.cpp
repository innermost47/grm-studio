// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// A response made into resonances: least squares exact on a consistent system, a known sum of resonances completed
// to the last digits, and an air column's impedance and transfer (test_bore_impedance's bores) played by their free
// modes and exact residues within 0.15 dB from 50 Hz to 3 kHz, where every measurement of [S07] stops.
#include <algorithm>
#include <cmath>
#include <complex>
#include <cstdio>
#include <numbers>
#include <string>
#include <vector>

#include "constants/air_columns.hpp"
#include "constants/didgeridoo/bore.hpp"
#include "kit/least_squares.hpp"
#include "modules/resonators/bore_impedance.hpp"
#include "modules/resonators/bore_modes.hpp"
#include "modules/resonators/resonance_fit.hpp"
#include "support/test_report.hpp"

using namespace grms;
using namespace grms::didgeridoo;

namespace
{
using Complex = std::complex<double>;
constexpr double TWO_PI = 2.0 * std::numbers::pi;
constexpr double LOWEST = 50.0, HIGHEST = 3000.0; // Hz, the band [S07] measured

void check_least_squares(test::TestReport& report)
{
    // y = 2 - 3 x + 0.5 x^2 at seven points: found exactly
    std::vector<double> a, b;
    for (int i = 0; i < 7; ++i)
    {
        const double x = i - 3.0;
        a.insert(a.end(), {1.0, x, x * x});
        b.push_back(2.0 - 3.0 * x + 0.5 * x * x);
    }
    const auto x = LeastSquares::solve(a, b, 7, 3);
    report.expect(std::fabs(x[0] - 2.0) < 1e-12 && std::fabs(x[1] + 3.0) < 1e-12 && std::fabs(x[2] - 0.5) < 1e-12,
                  "least squares solve a consistent system exactly");
}

std::vector<double> band(double step)
{
    std::vector<double> omegas;
    for (double f = LOWEST; f <= HIGHEST; f += step)
        omegas.push_back(TWO_PI * f);
    return omegas;
}

void check_known_sum(test::TestReport& report)
{
    ModalResponse known{{{-20.0, 400.0}, {-35.0, 1300.0}, {-80.0, 4100.0}},
                        {{1.0e6, 2.0e5}, {-3.0e5, 4.0e5}, {7.0e5, -1.0e5}},
                        2.5e5};
    known.proportional = 120.0;
    const ModalResponse found = ResonanceFit::completed(
        known.poles, known.residues, [&](double omega) { return ResonanceFit::value(known, omega); }, band(5.0));
    report.expect(std::fabs(found.direct / known.direct - 1.0) < 1e-9 &&
                      std::fabs(found.proportional / known.proportional - 1.0) < 1e-9,
                  "a known sum of resonances: its direct and proportional terms found again");
}

// the largest gap, in dB, between the sum and the response it stands for, over the band
template <class Target>
double largest_gap(const ModalResponse& sum, const Target& target)
{
    double gap = 0.0;
    for (const double omega : band(0.5))
        gap = std::max(gap, std::fabs(20.0 * std::log10(std::abs(ResonanceFit::value(sum, omega)) /
                                                       std::abs(target(omega)))));
    return gap;
}

void check_bore(test::TestReport& report, const std::string& name, const BoreProfile& profile)
{
    const BoreImpedance bore(profile);
    const BoreResponse response = BoreModes::of(bore, LOWEST, HIGHEST);
    // every free mode rings: c Z_R + d vanishes there, against its size on the real axis
    bool free = true;
    for (const Complex pole : response.input.poles)
    {
        const Complex omega = pole / Complex{0.0, 1.0};
        free = free && std::abs(bore.free(omega)) < 1e-6 * std::abs(bore.free(omega.real()));
    }
    report.expect(free, name + ": its " + std::to_string(response.input.poles.size()) + " free modes ring freely");
    const double z_gap = largest_gap(response.input, [&](double omega) { return bore.input(omega); });
    const double u_gap = largest_gap(response.radiated, [&](double omega) { return bore.radiated_flow(omega); });
    std::printf("  %s: impedance within %.4f dB, radiated flow within %.4f dB\n", name.c_str(), z_gap, u_gap);
    // the wall losses grow as the root of the frequency, a branch cut no sum of poles follows exactly: its trace is
    // largest where the response is smallest (the first minima of the impedance, 55 dB under its maxima)
    report.expect(z_gap < 0.15, name + ": its impedance played by its free modes within 0.15 dB");
    report.expect(u_gap < 0.15, name + ": the flow it radiates played by its free modes alone within 0.15 dB");
}
} // namespace

int main()
{
    test::TestReport report("resonance_fit");
    check_least_squares(report);
    check_known_sum(report);
    check_bore(report, "the cylinder of [F06] Table I", {{{1.3, 0.040, 0.040}}, ROUGH_WALL_LOSS});
    check_bore(report, "a flared smooth bore",
               {{CALIBRATION_BORE.begin(), CALIBRATION_BORE.end()}, air_columns::SMOOTH_WALL_LOSS});
    return report.finish();
}
