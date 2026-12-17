// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once

#include <complex>
#include <cstddef>

namespace grms
{
// two modes of two instruments that drive each other through the air (session/sympathy/air_sympathy.hpp): each
// instrument and its oscillator, how each rings, and the rate each drives the other's complex velocity
// (dz_a/dt += to_a z_b, 1/s), and what each takes of the other over a stretch of the design's length, worked out once
struct AirCoupling
{
    std::size_t instrument_a = 0, index_a = 0;
    std::size_t instrument_b = 0, index_b = 0;
    double frequency_a = 0.0, decay_a = 0.0; // rad/s, 1/s
    double frequency_b = 0.0, decay_b = 0.0;
    std::complex<double> to_a, to_b;
    std::complex<double> over_a, over_b; // s: (exp(lambda T) - 1) / lambda for each, T the design's stretch

    bool operator==(const AirCoupling&) const = default;
};
} // namespace grms
