// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// The state of a second-order filter, transposed direct form II; its coefficients are designed elsewhere
// (kit/butterworth.hpp) and may change between two samples.
#pragma once

#include "models/biquad_coefficients.hpp"

namespace grms
{
class Biquad
{
public:
    double process(const BiquadCoefficients& k, double x)
    {
        const double y = k.b0 * x + s1_;
        s1_ = k.b1 * x - k.a1 * y + s2_;
        s2_ = k.b2 * x - k.a2 * y;
        return y;
    }

    void reset() { s1_ = s2_ = 0.0; }

private:
    double s1_ = 0.0, s2_ = 0.0;
};
} // namespace grms
