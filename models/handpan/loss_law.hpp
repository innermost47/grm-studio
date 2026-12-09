// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once

#include <array>
#include <cstddef>

#include "constants/handpan/sound.hpp"
#include "models/measured.hpp"

namespace grms::handpan
{
// how long the tuned modes ring: T60 = t60_at_reference[mode] * (f1 / reference)^slope, f1 the field's fundamental
struct LossLaw
{
    std::array<Measured, static_cast<std::size_t>(TUNED_MODES)> t60_at_reference; // s, at the reference fundamental
    double slope;               // dimensionless, signed
    double slope_sigma;         // absolute
    double reference_frequency; // Hz
};
} // namespace grms::handpan
