// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// A response computed at every frequency (an air column's impedance, its transfer) made into a sum of resonances that
// a body can play in time (models/modal_response.hpp). Its poles given (an air column's free modes,
// modules/resonators/bore_modes.hpp), the residues and the direct term are the ones that bring the sum closest to the
// response over a band, in relative terms (each frequency weighted by the response's own size, so the minima count as much as the
// maxima): a linear least squares, solved once.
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

    // the residues and the direct term that bring the sum of `poles` closest to `target` (a callable from w, rad/s,
    // to the complex response) at each of `omegas`
    template <class Target>
    static ModalResponse fitted(const std::vector<Complex>& poles, const Target& target,
                                const std::vector<double>& omegas)
    {
        const std::size_t columns = 2 * poles.size() + 1, rows = 2 * omegas.size();
        std::vector<double> a(rows * columns), b(rows);
        for (std::size_t i = 0; i < omegas.size(); ++i)
        {
            const Complex s{0.0, omegas[i]}, wanted = target(omegas[i]);
            const double weight = 1.0 / std::abs(wanted);
            double* re = &a[2 * i * columns];
            double* im = &a[(2 * i + 1) * columns];
            for (std::size_t n = 0; n < poles.size(); ++n)
            {
                // r / (s - p) + conj(r) / (s - conj(p)), split by the real and imaginary parts of r
                const Complex by_real = 1.0 / (s - poles[n]) + 1.0 / (s - std::conj(poles[n]));
                const Complex by_imaginary = Complex{0.0, 1.0} / (s - poles[n]) -
                                             Complex{0.0, 1.0} / (s - std::conj(poles[n]));
                re[2 * n] = weight * by_real.real();
                im[2 * n] = weight * by_real.imag();
                re[2 * n + 1] = weight * by_imaginary.real();
                im[2 * n + 1] = weight * by_imaginary.imag();
            }
            re[columns - 1] = weight;
            im[columns - 1] = 0.0;
            b[2 * i] = weight * wanted.real();
            b[2 * i + 1] = weight * wanted.imag();
        }
        const std::vector<double> x = LeastSquares::solve(std::move(a), std::move(b), rows, columns);
        ModalResponse response{poles, {}, x.back()};
        for (std::size_t n = 0; n < poles.size(); ++n)
            response.residues.emplace_back(x[2 * n], x[2 * n + 1]);
        return response;
    }

    // the sum at w (rad/s)
    static Complex value(const ModalResponse& response, double omega)
    {
        const Complex s{0.0, omega};
        Complex sum = response.direct;
        for (std::size_t n = 0; n < response.poles.size(); ++n)
            sum += response.residues[n] / (s - response.poles[n]) +
                   std::conj(response.residues[n]) / (s - std::conj(response.poles[n]));
        return sum;
    }
};
} // namespace grms
