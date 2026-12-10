// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// A published value and its spread: the unit of every sourced constant of the studio (no JUCE, no GRM).
#pragma once

#include <numbers>

namespace grms
{
// a positive quantity as published: its value and its relative spread (one standard deviation, or half the
// published range), which becomes the sigma of the measurement in a GRM network
struct Measured
{
    double value;
    double spread;

    // the sigma a network takes, in dex (log10 units)
    constexpr double sigma_dex() const { return spread / std::numbers::ln10; }
    constexpr double low() const { return value * (1.0 - spread); }
    constexpr double high() const { return value * (1.0 + spread); }

    constexpr bool operator==(const Measured&) const = default;
};
} // namespace grms
