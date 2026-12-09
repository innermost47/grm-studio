// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// Measures the levels of a struck note's modes against its fundamental: the same measure for a recording and for the
// model, so that the two compare (constants/handpan/calibration.hpp). The window starts 20 ms after the onset (past the
// contact) and lasts 0.5 s. The attack is what sounds above every mode (ten times the fundamental and up) around the
// onset, while the finger is on the steel: its rms over 2 ms before to 12 ms after the onset, against the
// fundamental's amplitude.
#pragma once

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <span>

#include "constants/audio.hpp"
#include "constants/handpan/calibration.hpp"
#include "kit/biquad.hpp"
#include "kit/butterworth.hpp"
#include "kit/level_meter.hpp"
#include "kit/spectrum_probe.hpp"
#include "models/handpan/mode_levels.hpp"

namespace grms::handpan
{
class ModeLevelMeter
{
public:
    static ModeLevels measure(std::span<const float> samples, double sample_rate, double nominal_frequency)
    {
        const SpectrumProbe probe(samples, sample_rate);
        const double t = LevelMeter::onset(samples, sample_rate).value_or(0.0) + LEVELS_SKIP;
        const SpectralPeak f1 = probe.strongest(nominal_frequency * FUNDAMENTAL_LOW,
                                                nominal_frequency * FUNDAMENTAL_HIGH, t, LEVELS_WINDOW);
        const auto relative = [&](double ratio, double spread) {
            const double f = f1.frequency * ratio;
            return probe.strongest(f * (1 - spread), f * (1 + spread), t, LEVELS_WINDOW).level - f1.level;
        };
        ModeLevels levels;
        levels.fundamental_frequency = f1.frequency;
        levels.octave = relative(2.0, TUNED_BAND);
        levels.fifth = relative(3.0, TUNED_BAND);
        levels.untuned = relative(UNTUNED_CENTRE, UNTUNED_BAND);
        levels.untuned_band_floor =
            probe.floor(UNTUNED_LOW * f1.frequency, UNTUNED_HIGH * f1.frequency, t, LEVELS_WINDOW) - f1.level;
        // a Hann-windowed Goertzel sums a tone of amplitude A to A N / 4
        const double fundamental_amplitude = 4.0 * std::pow(10.0, f1.level / 20.0) / (LEVELS_WINDOW * sample_rate);
        levels.attack = 20.0 * std::log10(attack_rms(samples, sample_rate, t - LEVELS_SKIP,
                                                     ATTACK_CUTOFF_RATIO * f1.frequency) /
                                              fundamental_amplitude +
                                          audio::LEVEL_FLOOR);
        return levels;
    }

private:
    // the rms above `cutoff` (two Butterworth high-passes: 24 dB per octave) around the onset
    static double attack_rms(std::span<const float> samples, double sample_rate, double onset, double cutoff)
    {
        const BiquadCoefficients k = butterworth::high_pass(cutoff, sample_rate);
        Biquad first, second;
        const auto begin = static_cast<std::size_t>(std::max(0.0, onset - ATTACK_BEFORE) * sample_rate);
        const auto end = std::min(samples.size(), static_cast<std::size_t>((onset + ATTACK_AFTER) * sample_rate));
        double sum = 0.0;
        for (std::size_t n = 0; n < end; ++n)
        {
            const double y = second.process(k, first.process(k, samples[n]));
            if (n >= begin)
                sum += y * y;
        }
        return end > begin ? std::sqrt(sum / static_cast<double>(end - begin)) : 0.0;
    }
};
} // namespace grms::handpan
