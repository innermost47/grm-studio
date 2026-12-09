// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// The interaural probe measures known pairs: a noise and its copy delayed by a known number of samples on either side,
// its copy scaled by a known level, a quieter ear with ringing before its sound (what fools an onset threshold).
#include <cmath>
#include <cstddef>
#include <string>
#include <vector>

#include "kit/interaural_probe.hpp"
#include "support/signals.hpp"
#include "support/test_report.hpp"

using namespace grms;

namespace
{
constexpr std::size_t LENGTH = 512;
constexpr std::size_t MAX_LAG = 64;

std::vector<float> noise_of(std::size_t count, unsigned seed)
{
    std::vector<float> x;
    for (const double v : test::noise(count, seed))
        x.push_back(static_cast<float>(0.5 * v));
    return x;
}

std::vector<float> delayed(const std::vector<float>& x, std::size_t samples, float gain)
{
    std::vector<float> y(x.size(), 0.0f);
    for (std::size_t n = samples; n < x.size(); ++n)
        y[n] = gain * x[n - samples];
    return y;
}
} // namespace

int main()
{
    test::TestReport report("interaural_probe");
    const std::vector<float> noise = noise_of(LENGTH, 7);

    for (const std::size_t d : {0u, 1u, 17u, 40u})
    {
        report.expect(InterauralProbe::lag(noise, delayed(noise, d, 0.3f), MAX_LAG) == static_cast<long>(d),
                      "the right ear delayed by " + std::to_string(d) + " samples lags by as much");
        report.expect(InterauralProbe::lag(delayed(noise, d, 0.3f), noise, MAX_LAG) == -static_cast<long>(d),
                      "the left ear delayed by " + std::to_string(d) + " samples: the right one hears first");
    }
    report.expect(InterauralProbe::lag(noise, delayed(noise, 30, -0.5f), MAX_LAG) == 30,
                  "an inverted ear is aligned as well (the magnitude of the correlation)");
    report.expect_near(InterauralProbe::time_difference(noise, delayed(noise, 24, 1.0f), MAX_LAG, 48000.0),
                       24.0 / 48000.0, 1e-12, "the lag in seconds");

    report.expect_near(InterauralProbe::level_difference(noise, delayed(noise, 0, 0.1f)), 20.0, 1e-6,
                       "a right ear ten times quieter: 20 dB");

    // the quieter ear rings faintly before its sound arrives, 40 samples after the left one
    std::vector<float> quiet = delayed(noise, 40, 0.1f);
    for (std::size_t n = 0; n < 40; ++n)
        quiet[n] = 0.02f * static_cast<float>(std::sin(0.9 * static_cast<double>(n)));
    report.expect(InterauralProbe::lag(noise, quiet, MAX_LAG) == 40, "ringing before the sound does not move the lag");
    return report.finish();
}
