// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// Test signals whose levels and frequencies are known exactly.
#pragma once

#include <cmath>
#include <cstddef>
#include <numbers>
#include <random>
#include <vector>

namespace grms::test
{
// a sum of sines, each one (frequency Hz, amplitude), over `seconds`, starting after `delay` seconds of silence
struct Tone
{
    double frequency;
    double amplitude;
};

inline std::vector<float> tones(const std::vector<Tone>& parts, double sample_rate, double seconds, double delay = 0.0)
{
    std::vector<float> out(static_cast<std::size_t>((delay + seconds) * sample_rate), 0.0f);
    const auto first = static_cast<std::size_t>(delay * sample_rate);
    for (std::size_t n = first; n < out.size(); ++n)
    {
        const double t = static_cast<double>(n - first) / sample_rate;
        double sample = 0.0;
        for (const Tone& part : parts)
            sample += part.amplitude * std::sin(2.0 * std::numbers::pi * part.frequency * t);
        out[n] = static_cast<float>(sample);
    }
    return out;
}

// `count` samples of uniform noise in [-1, 1], the same for a given seed within one program: what drives a filter
// through every state when two implementations of it are compared
inline std::vector<double> noise(std::size_t count, unsigned seed)
{
    std::mt19937 generator(seed);
    std::uniform_real_distribution<double> uniform(-1.0, 1.0);
    std::vector<double> out(count);
    for (double& sample : out)
        sample = uniform(generator);
    return out;
}
} // namespace grms::test
