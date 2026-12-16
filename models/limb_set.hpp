// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once

#include <bit>
#include <cstdint>
#include <initializer_list>

#include "models/limb.hpp"

namespace grms
{
// a few limbs of one player
struct LimbSet
{
    std::uint8_t bits = 0;

    constexpr LimbSet() = default;
    constexpr LimbSet(std::initializer_list<Limb> limbs)
    {
        for (const Limb limb : limbs)
            bits = static_cast<std::uint8_t>(bits | bit(limb));
    }

    constexpr bool has(Limb limb) const { return (bits & bit(limb)) != 0; }
    constexpr LimbSet with(Limb limb) const { return of(static_cast<std::uint8_t>(bits | bit(limb))); }
    constexpr LimbSet without(LimbSet other) const { return of(static_cast<std::uint8_t>(bits & ~other.bits)); }
    constexpr LimbSet joined(LimbSet other) const { return of(static_cast<std::uint8_t>(bits | other.bits)); }
    constexpr int count() const { return std::popcount(bits); }
    constexpr bool empty() const { return bits == 0; }

    constexpr bool operator==(const LimbSet&) const = default;

private:
    static constexpr std::uint8_t bit(Limb limb) { return static_cast<std::uint8_t>(1u << static_cast<unsigned>(limb)); }
    static constexpr LimbSet of(std::uint8_t bits)
    {
        LimbSet set;
        set.bits = bits;
        return set;
    }
};
} // namespace grms
