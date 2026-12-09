// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once

namespace grms
{
// the coefficients of a second-order filter (transposed direct form II), a0 normalised to 1; the default passes all
struct BiquadCoefficients
{
    double b0 = 1.0, b1 = 0.0, b2 = 0.0, a1 = 0.0, a2 = 0.0;

    bool operator==(const BiquadCoefficients&) const = default;
};
} // namespace grms
