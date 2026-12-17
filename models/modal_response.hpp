// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// A response as a sum of resonances: H(s) = proportional s + direct + sum of r / (s - p) + conj(r) / (s - conj(p)), each
// pole p with its residue r (s = j w, time as exp(j w t)). An impedance or a transfer a body plays in time, one
// oscillator a pole; an impedance that keeps growing above its poles (an inertance) has a proportional part.
#pragma once

#include <complex>
#include <vector>

namespace grms
{
struct ModalResponse
{
    std::vector<std::complex<double>> poles;    // 1/s, decaying (negative real part), above zero frequency
    std::vector<std::complex<double>> residues; // one per pole
    double direct = 0.0;                        // what the response keeps above every pole
    double proportional = 0.0;                  // its part growing as s (for an impedance, an inertance: Pa s2/m3)
};
} // namespace grms
