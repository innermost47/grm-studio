// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// The spectrum probe measures known tones: the level a Hann-windowed Goertzel gives a sine (A N / 4), the frequency
// of the strongest tone in a band within a quarter of the resolution, the ratio of two tones, the floor between them.
#include <cmath>
#include <stdexcept>
#include <vector>

#include "kit/spectrum_probe.hpp"
#include "support/signals.hpp"
#include "support/test_report.hpp"

using namespace grms;

int main()
{
    test::TestReport report("spectrum_probe");
    constexpr double RATE = 48000.0, WINDOW = 0.5, START = 0.1;
    const std::vector<float> sound = test::tones({{440.0, 0.5}, {661.3, 0.1}}, RATE, 1.0);
    const SpectrumProbe probe(sound, RATE);

    const double expected = 20.0 * std::log10(0.5 * WINDOW * RATE / 4.0);
    report.expect_near(probe.level(440.0, START, WINDOW), expected, 1e-3, "a sine's level is 20 log10(A N / 4)");

    const SpectralPeak a = probe.strongest(400.0, 480.0, START, WINDOW);
    report.expect(std::fabs(a.frequency - 440.0) <= 0.25 / WINDOW, "the strongest tone, within a quarter resolution");
    const SpectralPeak b = probe.strongest(600.0, 700.0, START, WINDOW);
    report.expect(std::fabs(b.frequency - 661.3) <= 0.25 / WINDOW, "a weaker tone in its own band");
    // within 1 % (0.14 dB): the search grid, a quarter of the resolution, does not fall exactly on 661.3 Hz
    report.expect_near(b.level - a.level, 20.0 * std::log10(0.1 / 0.5), 0.01, "the ratio of two tones, in dB");

    const double floor = probe.floor(1000.0, 2000.0, START, WINDOW);
    report.expect(floor < a.level - 60.0, "the floor of a band without tones lies far below them");

    bool refused = false;
    try
    {
        (void)probe.level(440.0, START, 0.0);
    }
    catch (const std::invalid_argument&)
    {
        refused = true;
    }
    report.expect(refused, "a window without samples is refused");
    return report.finish();
}
