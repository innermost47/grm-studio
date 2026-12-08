// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// The level meter measures known signals: a sine's peak and rms, where a sound starts, silence, non-finite samples.
#include <cmath>
#include <limits>
#include <vector>

#include "kit/level_meter.hpp"
#include "support/signals.hpp"
#include "support/test_report.hpp"

using namespace grms;

int main()
{
    test::TestReport report("level_meter");
    constexpr double RATE = 48000.0;
    const std::vector<float> sine = test::tones({{1000.0, 0.5}}, RATE, 1.0, 0.25);

    report.expect_near(LevelMeter::peak(sine), 0.5, 1e-6, "the peak of a sine is its amplitude");
    const std::span<const float> sounding(sine.data() + 12000, 48000);
    report.expect_near(LevelMeter::rms(sounding), 0.5 / std::sqrt(2.0), 1e-6, "the rms of a sine is A / sqrt 2");
    report.expect_near(LevelMeter::decibels(0.5), 20.0 * std::log10(0.5), 1e-9, "decibels of an amplitude");
    report.expect(LevelMeter::decibels(0.0) < -500.0, "silence is very low, not -inf");

    const auto onset = LevelMeter::onset(sine, RATE);
    report.expect(onset.has_value() && *onset >= 0.25 && *onset < 0.25 + 1.0 / 1000.0,
                  "a sound starts within the first period after its silence");
    report.expect(!LevelMeter::onset(std::vector<float>(100, 0.0f), RATE).has_value(), "silence has no onset");

    AudioBuffer buffer{{sine, std::vector<float>(sine.size(), 0.75f)}, RATE};
    report.expect(LevelMeter::peak(buffer) == 0.75f, "the peak of a buffer is the one of its loudest channel");
    report.expect(LevelMeter::finite(buffer), "finite samples are finite");
    buffer.channels[1][10] = std::numeric_limits<float>::quiet_NaN();
    report.expect(!LevelMeter::finite(buffer), "one NaN in one channel is found");
    return report.finish();
}
