// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// White noise, uniform in [-1/2, 1/2): SplitMix64 (S. Vigna, after G. Steele, D. Lea, C. Flood, "Fast splittable
// pseudorandom number generators", OOPSLA 2014), the top 53 bits made a double. Integer arithmetic only: the same
// bits on every compiler and processor for a given seed, so that a render is reproduced exactly.
#pragma once

#include <cstdint>

namespace grms
{
class WhiteNoise
{
public:
    explicit WhiteNoise(std::uint64_t seed = 0) : state_(seed) {}

    // the next sample, in [-1/2, 1/2)
    double next()
    {
        state_ += 0x9E3779B97F4A7C15ULL;
        std::uint64_t z = state_;
        z = (z ^ (z >> 30)) * 0xBF58476D1CE4E5B9ULL;
        z = (z ^ (z >> 27)) * 0x94D049BB133111EBULL;
        z ^= z >> 31;
        return static_cast<double>(z >> 11) * UNIT - 0.5;
    }

private:
    static constexpr double UNIT = 1.0 / 9007199254740992.0; // 2^-53
    std::uint64_t state_;
};
} // namespace grms
