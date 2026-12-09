// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// The FFT is the discrete Fourier transform computed by its definition, and its inverse gives the signal back.
#include <algorithm>
#include <cmath>
#include <complex>
#include <cstddef>
#include <numbers>
#include <stdexcept>
#include <string>
#include <vector>

#include "kit/fft.hpp"
#include "support/signals.hpp"
#include "support/test_report.hpp"

using namespace grms;

int main()
{
    test::TestReport report("fft");
    constexpr std::size_t N = 256;
    const std::vector<double> noise = test::noise(N, 11);
    std::vector<std::complex<double>> a(noise.begin(), noise.end());
    Fft::transform(a, false);

    double worst = 0.0;
    for (std::size_t k = 0; k < N; ++k)
    {
        std::complex<double> dft(0.0);
        for (std::size_t n = 0; n < N; ++n)
            dft += noise[n] * std::polar(1.0, -2.0 * std::numbers::pi * static_cast<double>(k * n % N) / N);
        worst = std::max(worst, std::abs(a[k] - dft));
    }
    report.expect(worst < 1e-10, "every bin is the DFT's (worst " + std::to_string(worst) + ")");

    Fft::transform(a, true);
    double back = 0.0;
    for (std::size_t n = 0; n < N; ++n)
        back = std::max(back, std::abs(a[n] - noise[n]));
    report.expect(back < 1e-12, "the inverse gives the signal back");

    report.expect(Fft::size_for(1) == 1 && Fft::size_for(256) == 256 && Fft::size_for(257) == 512,
                  "the size for a count is the next power of two");
    bool refused = false;
    try
    {
        std::vector<std::complex<double>> odd(12);
        Fft::transform(odd, false);
    }
    catch (const std::invalid_argument&)
    {
        refused = true;
    }
    report.expect(refused, "a size that is not a power of two is refused");
    return report.finish();
}
