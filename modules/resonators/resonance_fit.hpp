// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// A response computed at every frequency (an air column's impedance, its transfer) made into a sum of resonances that
// a body can play in time (models/modal_response.hpp). Its poles and their residues given (an air column's free modes,
// modules/resonators/bore_modes.hpp), what the modes left out above contribute below them is a direct and a
// proportional term, the ones that bring the sum closest to the response over a band, in relative terms (each
// frequency weighted by the response's own size, so the minima count as much as the maxima): a linear least squares.
// The residues are not fitted: free, they bring the sum as close but cancel each other by orders of magnitude, a sum
// that no longer rings like the body in time.
#pragma once

#include <cmath>
#include <complex>
#include <cstddef>
#include <utility>
#include <vector>

#include "kit/least_squares.hpp"
#include "models/modal_response.hpp"

namespace grms
{
class ResonanceFit
{
public:
    using Complex = std::complex<double>;

    // the direct and proportional terms that bring the sum of `poles` with their `residues` closest to `target` (a
    // callable from w, rad/s, to the complex response) at each of `omegas`: what the modes left out add below them
    // (each pair r / (s - p) + conj, well below |p|, is 2 Re(r) s / |p|^2 + ..., an inertance)
    template <class Target>
    static ModalResponse completed(const std::vector<Complex>& poles, const std::vector<Complex>& residues,
                                   const Target& target, const std::vector<double>& omegas)
    {
        ModalResponse response{poles, residues};
        constexpr std::size_t columns = 2;
        const std::size_t rows = 2 * omegas.size();
        std::vector<double> a(rows * columns), b(rows);
        for (std::size_t i = 0; i < omegas.size(); ++i)
        {
            const Complex wanted = target(omegas[i]), left = wanted - value(response, omegas[i]);
            const double weight = 1.0 / std::abs(wanted);
            a[2 * i * columns] = weight;                         // direct: real
            a[(2 * i + 1) * columns + 1] = weight * omegas[i];   // proportional: j w
            b[2 * i] = weight * left.real();
            b[2 * i + 1] = weight * left.imag();
        }
        const std::vector<double> x = LeastSquares::solve(std::move(a), std::move(b), rows, columns);
        response.direct = x[0];
        response.proportional = x[1];
        return response;
    }

    // the sum at w (rad/s)
    static Complex value(const ModalResponse& response, double omega)
    {
        const Complex s{0.0, omega};
        Complex sum = response.direct + s * response.proportional;
        for (std::size_t n = 0; n < response.poles.size(); ++n)
            sum += response.residues[n] / (s - response.poles[n]) +
                   std::conj(response.residues[n]) / (s - std::conj(response.poles[n]));
        return sum;
    }
};
} // namespace grms
