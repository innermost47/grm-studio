// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// The x that makes A x closest to b (A tall, its columns independent), by Householder reflections: A is never squared,
// so a system whose columns differ by orders of magnitude keeps its digits.
#pragma once

#include <cmath>
#include <cstddef>
#include <stdexcept>
#include <vector>

namespace grms
{
class LeastSquares
{
public:
    // A is `rows` x `columns`, row after row
    static std::vector<double> solve(std::vector<double> a, std::vector<double> b, std::size_t rows,
                                     std::size_t columns)
    {
        if (rows < columns || a.size() != rows * columns || b.size() != rows)
            throw std::invalid_argument("LeastSquares: a tall system, its sizes agreeing");
        std::vector<double> v(rows);
        for (std::size_t k = 0; k < columns; ++k)
        {
            double norm = 0.0;
            for (std::size_t i = k; i < rows; ++i)
                norm += a[i * columns + k] * a[i * columns + k];
            norm = std::sqrt(norm);
            if (!(norm > 0.0))
                throw std::domain_error("LeastSquares: dependent columns");
            const double alpha = a[k * columns + k] >= 0.0 ? -norm : norm;
            for (std::size_t i = k; i < rows; ++i)
                v[i] = a[i * columns + k];
            v[k] -= alpha;
            double vv = 0.0;
            for (std::size_t i = k; i < rows; ++i)
                vv += v[i] * v[i];
            for (std::size_t j = k; j < columns; ++j)
                reflect(v, vv, k, rows, [&](std::size_t i) -> double& { return a[i * columns + j]; });
            reflect(v, vv, k, rows, [&](std::size_t i) -> double& { return b[i]; });
        }
        std::vector<double> x(columns);
        for (std::size_t k = columns; k-- > 0;)
        {
            double sum = b[k];
            for (std::size_t j = k + 1; j < columns; ++j)
                sum -= a[k * columns + j] * x[j];
            x[k] = sum / a[k * columns + k];
        }
        return x;
    }

private:
    // y <- (I - 2 v v^T / v^T v) y, on rows k and below
    template <class Element>
    static void reflect(const std::vector<double>& v, double vv, std::size_t k, std::size_t rows,
                        const Element& y)
    {
        if (!(vv > 0.0))
            return;
        double s = 0.0;
        for (std::size_t i = k; i < rows; ++i)
            s += v[i] * y(i);
        s *= 2.0 / vv;
        for (std::size_t i = k; i < rows; ++i)
            y(i) -= s * v[i];
    }
};
} // namespace grms
