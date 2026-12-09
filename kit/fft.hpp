// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// A radix-2 FFT (from GRM Guitar), for the solver thread: responses weighted in frequency, spectra of tests.
#pragma once

#include <cmath>
#include <complex>
#include <cstddef>
#include <numbers>
#include <stdexcept>
#include <utility>
#include <vector>

namespace grms
{
class Fft
{
public:
    // the smallest power of two holding `count` samples
    static std::size_t size_for(std::size_t count)
    {
        std::size_t size = 1;
        while (size < count)
            size <<= 1;
        return size;
    }

    // in place; the size is a power of two; the inverse divides by the size
    static void transform(std::vector<std::complex<double>>& a, bool inverse)
    {
        const std::size_t n = a.size();
        if (n == 0 || (n & (n - 1)) != 0)
            throw std::invalid_argument("an FFT needs a power of two");
        for (std::size_t i = 1, j = 0; i < n; ++i)
        {
            std::size_t bit = n >> 1;
            for (; j & bit; bit >>= 1)
                j ^= bit;
            j ^= bit;
            if (i < j)
                std::swap(a[i], a[j]);
        }
        for (std::size_t length = 2; length <= n; length <<= 1)
        {
            const double angle = 2.0 * std::numbers::pi / static_cast<double>(length) * (inverse ? 1.0 : -1.0);
            const std::complex<double> step(std::cos(angle), std::sin(angle));
            for (std::size_t i = 0; i < n; i += length)
            {
                std::complex<double> w(1.0);
                for (std::size_t j = 0; j < length / 2; ++j)
                {
                    const std::complex<double> u = a[i + j], v = a[i + j + length / 2] * w;
                    a[i + j] = u + v;
                    a[i + j + length / 2] = u - v;
                    w *= step;
                }
            }
        }
        if (inverse)
            for (auto& x : a)
                x /= static_cast<double>(n);
    }
};
} // namespace grms
