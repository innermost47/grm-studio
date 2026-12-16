// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// An air column made into its free modes (models/bore_response.hpp). A free mode is where the column, its open end
// radiating, rings with nothing driving it: c Z_R + d = 0 at a complex frequency (modules/resonators/bore_impedance.hpp).
// Each is found by Newton's method from a maximum of the input impedance; then the residues of the input impedance and
// of the transfer are fitted over the band (modules/resonators/resonance_fit.hpp). Modes up to half again above the
// band are kept, so that the band's top is not left without its neighbours.
#pragma once

#include <algorithm>
#include <cmath>
#include <complex>
#include <numbers>
#include <vector>

#include "models/bore_response.hpp"
#include "modules/resonators/bore_impedance.hpp"
#include "modules/resonators/impedance_peaks.hpp"
#include "modules/resonators/resonance_fit.hpp"

namespace grms
{
class BoreModes
{
public:
    using Complex = std::complex<double>;

    // the column's free modes up to `highest` (Hz), as poles s = j w (1/s)
    static std::vector<Complex> free_modes(const BoreImpedance& bore, double highest)
    {
        const auto peaks = ImpedancePeaks::maxima([&](double f) { return std::abs(bore.input(TWO_PI * f)); },
                                                  SEARCH_FROM, highest, SEARCH_STEP);
        std::vector<Complex> poles;
        for (const ImpedancePeak& peak : peaks)
        {
            const Complex omega = refined(bore, TWO_PI * peak.frequency * Complex{1.0, 0.5 / peak.quality});
            const Complex pole = Complex{0.0, 1.0} * omega;
            const bool known = std::any_of(poles.begin(), poles.end(), [&](Complex other) {
                return std::abs(other - pole) <= SAME_MODE * std::abs(pole);
            });
            if (!known && pole.real() < 0.0 && pole.imag() > 0.0)
                poles.push_back(pole);
        }
        return poles;
    }

    // the column's input impedance and transfer as sums of its free modes, fitted from `lowest` to `highest` (Hz)
    static BoreResponse of(const BoreImpedance& bore, double lowest, double highest)
    {
        const std::vector<Complex> poles = free_modes(bore, highest * POLE_MARGIN);
        std::vector<double> omegas;
        for (double f = lowest; f <= highest; f += FIT_STEP)
            omegas.push_back(TWO_PI * f);
        return {ResonanceFit::fitted(poles, [&](double omega) { return bore.input(omega); }, omegas),
                ResonanceFit::fitted(poles, [&](double omega) { return bore.radiated_flow(omega); }, omegas), lowest,
                highest};
    }

private:
    static constexpr double TWO_PI = 2.0 * std::numbers::pi;
    static constexpr double SEARCH_FROM = 10.0;  // Hz, below every drone
    static constexpr double SEARCH_STEP = 0.25;  // Hz, finer than the sharpest peak measured ([S07]: Q 86 at 50 Hz)
    static constexpr double FIT_STEP = 1.0;      // Hz
    static constexpr double POLE_MARGIN = 1.5;   // modes kept above the band, relative to its top
    static constexpr double SAME_MODE = 1e-6;    // two starts that reach the same mode, relative
    static constexpr int NEWTON_STEPS = 50;
    static constexpr double CONVERGED = 1e-12;   // relative step
    static constexpr double DIFFERENCE = 1e-7;   // relative step of the derivative

    // Newton's method on c Z_R + d, from a start near a free mode
    static Complex refined(const BoreImpedance& bore, Complex omega)
    {
        for (int i = 0; i < NEWTON_STEPS; ++i)
        {
            const Complex h = DIFFERENCE * std::abs(omega);
            const Complex slope = (bore.free(omega + h) - bore.free(omega - h)) / (2.0 * h);
            const Complex step = bore.free(omega) / slope;
            omega -= step;
            if (std::abs(step) <= CONVERGED * std::abs(omega))
                break;
        }
        return omega;
    }
};
} // namespace grms
