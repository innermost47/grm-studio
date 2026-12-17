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
            const Elements e = elements(branch);
            sum += 1.0 / (j * omega * e.inertance + e.resistance + 1.0 / (j * omega * e.compliance));
        }
        return sum;
    }

    // Pa s/m3
    static Complex of(const VocalTract& tract, Complex omega) { return 1.0 / admittance(tract, omega); }

    // dY / dw: each branch's admittance differentiated, d(1/z)/dw = -z' / z^2
    static Complex admittance_slope(const VocalTract& tract, Complex omega)
    {
        const Complex j{0.0, 1.0};
        const Complex glottis = j * omega * tract.glottal_inertance + tract.lung_resistance;
        Complex dy = -j * tract.glottal_inertance / (glottis * glottis);
        for (const TractBranch& branch : tract.branches)
        {
            const Elements e = elements(branch);
            const Complex z = j * omega * e.inertance + e.resistance + 1.0 / (j * omega * e.compliance);
            dy -= (j * e.inertance - 1.0 / (j * omega * omega * e.compliance)) / (z * z);
        }
        return dy;
    }

    // w Y'(w) / Y(w): its real part, d ln|Y| / d ln w, is zero where the impedance's magnitude is a maximum or a
    // minimum
    static Complex log_slope(const VocalTract& tract, double omega)
    {
        return omega * admittance_slope(tract, omega) / admittance(tract, omega);
    }

    // a branch's elements: L = z / w0, C = 1 / (z w0), R = z / Q
    struct Elements
    {
        double inertance, compliance, resistance;
    };
    static Elements elements(const TractBranch& branch)
    {
        const double w0 = 2.0 * std::numbers::pi * branch.resonance;
        return {branch.impedance / w0, 1.0 / (branch.impedance * w0), branch.impedance / branch.quality};
    }
};
} // namespace grms
