// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// What a piece of a duct does at one frequency, as a transfer matrix: the pressure and the flow at its entry from
// those at its exit, p1 = a p2 + b U2, U1 = c p2 + d U2 (the flows into the entry and out of the exit).
#pragma once

#include <complex>

namespace grms
{
struct TwoPort
{
    std::complex<double> a;
    std::complex<double> b; // Pa s/m3
    std::complex<double> c; // m3/(Pa s)
    std::complex<double> d;
};
} // namespace grms
