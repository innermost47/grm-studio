// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// A range as published: what a set of measurements spanned, from its lowest to its highest (no JUCE, no GRM). A model
// is checked against it; a network takes it with grms::network::between.
#pragma once

namespace grms
{
struct MeasuredRange
{
    double low;
    double high;

    constexpr bool holds(double value) const { return value >= low && value <= high; }

    constexpr bool operator==(const MeasuredRange&) const = default;
};
} // namespace grms
