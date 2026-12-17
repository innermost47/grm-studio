// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// A vocal tract's impedance (modules/resonators/vocal_tract_impedance.hpp) as a sum of its modes, exactly: it is a
// ratio of polynomials, so Z(s) = L s + d + sum of r / (s - p) + conjugates, with no fit. Its poles are where its
// admittance vanishes (Newton's method from each maximum), each residue 1 / Y'(p); L is its branches' inertances in
// parallel (all of them are inertances far above their resonances), d what is left at zero frequency, where only the
// lungs conduct.
#pragma once

#include <cmath>
#include <complex>
#include <numbers>
#include <stdexcept>

#include "models/impedance_peak.hpp"
#include "models/modal_response.hpp"
#include "models/vocal_tract.hpp"
#include "modules/resonators/impedance_peaks.hpp"
#include "modules/resonators/vocal_tract_impedance.hpp"

namespace grms
{
class VocalTractModes
{
public:
    using Complex = std::complex<double>;

    static ModalResponse of(const VocalTract& tract)
    {
        const auto peaks = ImpedancePeaks::maxima(
            [&](double f) { return std::abs(VocalTractImpedance::of(tract, TWO_PI * f)); }, SEARCH_FROM, SEARCH_TO,
            SEARCH_STEP);
        ModalResponse response;
        for (const ImpedancePeak& peak : peaks)
        {
            Complex omega = TWO_PI * peak.frequency * Complex{1.0, 0.5 / peak.quality};
            for (int i = 0; i < NEWTON_STEPS; ++i)
            {
                const Complex step =
                    VocalTractImpedance::admittance(tract, omega) / VocalTractImpedance::admittance_slope(tract, omega);
                omega -= step;
                if (std::abs(step) <= CONVERGED * std::abs(omega))
                    break;
            }
            // s = j w; dY/ds = -j dY/dw, so the residue 1 / Y'(s) is j / Y'(w)
            response.poles.push_back(Complex{0.0, 1.0} * omega);
            response.residues.push_back(Complex{0.0, 1.0} / VocalTractImpedance::admittance_slope(tract, omega));
        }
        if (response.poles.size() != tract.branches.size())
            throw std::runtime_error("VocalTractModes: one mode per branch");
        double conductance = 1.0 / tract.glottal_inertance;
        for (const TractBranch& branch : tract.branches)
            conductance += 1.0 / VocalTractImpedance::elements(branch).inertance;
        response.proportional = 1.0 / conductance;
        response.direct = tract.lung_resistance;
        for (std::size_t n = 0; n < response.poles.size(); ++n)
            response.direct -= 2.0 * (response.residues[n] / -response.poles[n]).real();
        return response;
    }

private:
    static constexpr double TWO_PI = 2.0 * std::numbers::pi;
    static constexpr double SEARCH_FROM = 20.0;  // Hz
    static constexpr double SEARCH_TO = 8000.0;  // Hz, above every tract maximum measured [T06]
    static constexpr double SEARCH_STEP = 1.0;   // Hz, the tract's maxima are broad (Q about 10)
    static constexpr int NEWTON_STEPS = 50;
    static constexpr double CONVERGED = 1e-13;
};
} // namespace grms
