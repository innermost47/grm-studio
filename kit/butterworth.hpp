// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// Second-order Butterworth filters (Q = 1 / sqrt 2), designed with R. Bristow-Johnson's audio EQ cookbook.
#pragma once

#include <cmath>
#include <numbers>

#include "constants/audio.hpp"
#include "models/biquad_coefficients.hpp"

namespace grms::butterworth
{
// a high-pass at `cutoff` Hz, held below audio::FILTER_CUTOFF_LIMIT of the sample rate
inline BiquadCoefficients high_pass(double cutoff, double sample_rate)
{
    const double w =
        2.0 * std::numbers::pi * std::fmin(cutoff, audio::FILTER_CUTOFF_LIMIT * sample_rate) / sample_rate;
    const double alpha = std::sin(w) / std::sqrt(2.0), c = std::cos(w), a0 = 1.0 + alpha;
    return {(1.0 + c) / (2.0 * a0), -(1.0 + c) / a0, (1.0 + c) / (2.0 * a0), -2.0 * c / a0, (1.0 - alpha) / a0};
}
} // namespace grms::butterworth
