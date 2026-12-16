// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// The impedance of a vocal tract (models/vocal_tract.hpp) just inside the lips: its branches in parallel, each a
// series L R C, with the glottis and the lungs (L in series with R) [F06] Fig. 2(d). Time as exp(j w t), w complex
// where a free mode is sought.
#pragma once

#include <complex>
#include <numbers>

#include "models/vocal_tract.hpp"

namespace grms
{
class VocalTractImpedance
{
public:
    using Complex = std::complex<double>;

    // what flows for a unit pressure: the sum of the branches' admittances (m3/(Pa s))
    static Complex admittance(const VocalTract& tract, Complex omega)
    {
        const Complex j{0.0, 1.0};
        Complex sum = 1.0 / (j * omega * tract.glottal_inertance + tract.lung_resistance);
        for (const TractBranch& branch : tract.branches)
        {
            // L = z / w0, C = 1 / (z w0), R = z / Q
            const double w0 = 2.0 * std::numbers::pi * branch.resonance;
            const double inertance = branch.impedance / w0, compliance = 1.0 / (branch.impedance * w0);
            sum += 1.0 / (j * omega * inertance + branch.impedance / branch.quality + 1.0 / (j * omega * compliance));
        }
        return sum;
    }

    // Pa s/m3
    static Complex of(const VocalTract& tract, Complex omega) { return 1.0 / admittance(tract, omega); }

    // w Y'(w) / Y(w): its real part, d ln|Y| / d ln w, is zero where the impedance's magnitude is a maximum or a
    // minimum (exact, each branch's admittance differentiated: d(1/z)/dw = -z' / z^2)
    static Complex log_slope(const VocalTract& tract, double omega)
    {
        const Complex j{0.0, 1.0};
        const Complex glottis = j * omega * tract.glottal_inertance + tract.lung_resistance;
        Complex y = 1.0 / glottis, dy = -j * tract.glottal_inertance / (glottis * glottis);
        for (const TractBranch& branch : tract.branches)
        {
            const double w0 = 2.0 * std::numbers::pi * branch.resonance;
            const double inertance = branch.impedance / w0, compliance = 1.0 / (branch.impedance * w0);
            const Complex z = j * omega * inertance + branch.impedance / branch.quality + 1.0 / (j * omega * compliance);
            const Complex dz = j * inertance - 1.0 / (j * omega * omega * compliance);
            y += 1.0 / z;
            dy -= dz / (z * z);
        }
        return omega * dy / y;
    }
};
} // namespace grms
