// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// The player's vocal tract: [F06]'s Table I network has its two minima where [F06] puts them, a maximum between; the
// tract solved from [T06] and [T05] has its maxima where they were measured, as high, and its formant at 1.8 kHz; the
// low tongue stays near 1 MPa s/m3, with no strong maximum.
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <numbers>
#include <string>

#include "constants/didgeridoo/bore.hpp"
#include "constants/didgeridoo/vocal_tract.hpp"
#include "instruments/didgeridoo/vocal_tract_network.hpp"
#include "modules/propagation/air_density.hpp"
#include "modules/resonators/impedance_peaks.hpp"
#include "modules/resonators/resonance_fit.hpp"
#include "modules/resonators/vocal_tract_impedance.hpp"
#include "modules/resonators/vocal_tract_modes.hpp"
#include "support/test_report.hpp"

using namespace grms;
using namespace grms::didgeridoo;

namespace
{
constexpr double TWO_PI = 2.0 * std::numbers::pi;
constexpr double STEP = 1.0; // Hz

double magnitude(const VocalTract& tract, double hertz)
{
    return std::abs(VocalTractImpedance::of(tract, TWO_PI * hertz));
}

void check_table_one(test::TestReport& report)
{
    const VocalTract tract{{{MODEL_TRACT_MINIMA[0], MODEL_TRACT_QUALITY, MODEL_TRACT_IMPEDANCE},
                            {MODEL_TRACT_MINIMA[1], MODEL_TRACT_QUALITY, MODEL_TRACT_IMPEDANCE}},
                           AirDensity::of(AirConditions{}) * GLOTTAL_LENGTH / GLOTTAL_AREA,
                           LUNG_RESISTANCE};
    const auto of = [&](double f) { return magnitude(tract, f); };
    const auto minima = ImpedancePeaks::minima(of, 1000.0, 3000.0, STEP);
    const auto maxima = ImpedancePeaks::maxima(of, 1000.0, 3000.0, STEP);
    report.expect(minima.size() == 2, "Table I's tract has two minima above 1 kHz [F06]");
    if (minima.size() == 2)
    {
        report.expect_near(minima[0], MODEL_TRACT_MINIMA[0], 0.02, "its first minimum at 1.5 kHz [F06]");
        report.expect_near(minima[1], MODEL_TRACT_MINIMA[1], 0.02, "its second minimum at 2.5 kHz [F06]");
    }
    const bool between = maxima.size() == 1 && minima.size() == 2 && minima[0] < maxima[0].frequency &&
                         maxima[0].frequency < minima[1];
    report.expect(between, "a maximum separates them [F06]");
    if (between)
        std::printf("  Table I: maximum %.0f Hz, %.2f MPa s/m3\n", maxima[0].frequency, maxima[0].magnitude * 1e-6);
}

void check_high_tongue(test::TestReport& report)
{
    const VocalTract tract = VocalTractNetwork::high_tongue();
    std::printf("  glottis: %.1f mm2\n", AirDensity::of(AirConditions{}) * GLOTTAL_LENGTH / tract.glottal_inertance * 1e6);
    for (const TractBranch& b : tract.branches)
        std::printf("  branch: %.0f Hz, Q %.1f, %.2f MPa s/m3\n", b.resonance, b.quality, b.impedance * 1e-6);
    const auto of = [&](double f) { return magnitude(tract, f); };
    const auto maxima = ImpedancePeaks::maxima(of, 1000.0, 3000.0, STEP);
    report.expect(maxima.size() == HIGH_TONGUE_PEAKS.size(), "tongue high: three maxima between 1 and 3 kHz [T06]");
    for (std::size_t i = 0; i < maxima.size() && i < HIGH_TONGUE_PEAKS.size(); ++i)
    {
        const std::string which = "tongue high, maximum " + std::to_string(i + 1);
        std::printf("  maximum %zu: %.0f Hz, %.2f MPa s/m3\n", i + 1, maxima[i].frequency, maxima[i].magnitude * 1e-6);
        report.expect(std::fabs(maxima[i].frequency - HIGH_TONGUE_PEAKS[i]) <= ABOUT_FREQUENCY,
                      which + " where it was measured [T06]");
        report.expect(TRACT_PEAKS.holds(maxima[i].magnitude), which + " as high as measured ones [T06]");
    }
    if (!maxima.empty())
        report.expect_near(maxima[0].magnitude, HIGH_TONGUE_FIRST_PEAK.value, 2.0 * HIGH_TONGUE_FIRST_PEAK.spread,
                           "the first one about 8 MPa, within two sigmas [T06]");
    const auto minima = ImpedancePeaks::minima(of, 1000.0, 3000.0, STEP);
    report.expect(std::any_of(minima.begin(), minima.end(),
                              [](double f) { return std::fabs(f - HIGH_DRONE_FORMANT) <= ABOUT_FREQUENCY; }),
                  "its formant, a minimum, at 1.8 kHz [T05]");
}

void check_modes(test::TestReport& report)
{
    for (const VocalTract& tract : {VocalTractNetwork::high_tongue(), VocalTractNetwork::low_tongue()})
    {
        const ModalResponse modes = VocalTractModes::of(tract);
        bool exact = true;
        for (double f = 1.0; f <= 20000.0; f *= 1.01)
            exact = exact && std::abs(ResonanceFit::value(modes, TWO_PI * f) /
                                          VocalTractImpedance::of(tract, TWO_PI * f) - 1.0) < 1e-9;
        report.expect(exact, "the tract is exactly the sum of its modes, from 1 Hz to 20 kHz");
    }
}

void check_low_tongue(test::TestReport& report)
{
    const VocalTract tract = VocalTractNetwork::low_tongue();
    double largest = 0.0;
    for (double f = 1000.0; f <= 3000.0; f += STEP)
        largest = std::max(largest, magnitude(tract, f));
    std::printf("  tongue low: largest %.2f MPa s/m3 in 1-3 kHz\n", largest * 1e-6);
    report.expect(largest <= 1.5 * LOW_TONGUE_LEVEL && largest < TRACT_PEAKS.low,
                  "tongue low: no strong maximum, about 1 MPa s/m3 [T06]");
}
} // namespace

int main()
{
    test::TestReport report("vocal_tract");
    check_table_one(report);
    check_high_tongue(report);
    check_low_tongue(report);
    check_modes(report);
    return report.finish();
}
