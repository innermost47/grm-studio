// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// Luck drawn by what it is for, not by when it is asked (from GRM Guitar's core/dice.hpp). A generator handing out
// numbers in sequence ties every draw to all the draws before it: change one thing and everything after it is drawn
// again, the player seeming to play the whole part anew. Here a draw is a pure function of the seed, its purpose (a
// number the caller gives each kind of draw: two purposes never share a number), where it is for (a key: a knot, a
// beat) and a slot (a lane, a string): the same thing, on the same seed, is drawn the same way wherever the others are.
#pragma once

#include <cmath>
#include <cstddef>
#include <cstdint>
#include <numbers>

namespace grms
{
class Dice
{
public:
    Dice() = default;
    explicit Dice(std::uint64_t seed) : seed_(seed) {}

    // 64 well mixed bits
    std::uint64_t bits(std::uint32_t purpose, std::int64_t key, std::int64_t slot = 0, std::uint32_t draw = 0) const
    {
        std::uint64_t x = mix(seed_ ^ (static_cast<std::uint64_t>(purpose) << 32 | draw));
        x = mix(x ^ static_cast<std::uint64_t>(key));
        return mix(x ^ static_cast<std::uint64_t>(slot) * GOLDEN);
    }

    // in [0, 1)
    double uniform(std::uint32_t purpose, std::int64_t key, std::int64_t slot = 0, std::uint32_t draw = 0) const
    {
        return static_cast<double>(bits(purpose, key, slot, draw) >> 11) * UNIT;
    }

    // one of `count` (count > 0)
    std::size_t pick(std::uint32_t purpose, std::int64_t key, std::int64_t slot, std::size_t count) const
    {
        return static_cast<std::size_t>(uniform(purpose, key, slot) * static_cast<double>(count));
    }

    // a normal draw (mean 0, deviation 1), Box-Muller
    double normal(std::uint32_t purpose, std::int64_t key, std::int64_t slot = 0) const
    {
        const double u1 = 1.0 - uniform(purpose, key, slot, 0); // (0, 1]: the logarithm stays finite
        const double u2 = uniform(purpose, key, slot, 1);
        return std::sqrt(-2.0 * std::log(u1)) * std::cos(2.0 * std::numbers::pi * u2);
    }

private:
    static constexpr std::uint64_t GOLDEN = 0x9E3779B97F4A7C15ull;
    static constexpr double UNIT = 1.0 / 9007199254740992.0; // 2^-53

    // SplitMix64's finaliser
    static std::uint64_t mix(std::uint64_t x)
    {
        x += GOLDEN;
        x = (x ^ (x >> 30)) * 0xBF58476D1CE4E5B9ull;
        x = (x ^ (x >> 27)) * 0x94D049BB133111EBull;
        return x ^ (x >> 31);
    }

    std::uint64_t seed_ = 0;
};
} // namespace grms
