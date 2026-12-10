// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// The dot products of a window against kernels: four floats at a time give the definition; eight at a time (AVX,
// where this processor has it) give the same bits as four, window after window; the best of them too.
#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdio>
#include <vector>

#include "kit/cpu_features.hpp"
#include "kit/dot_products.hpp"
#include "support/signals.hpp"
#include "support/test_report.hpp"

using namespace grms;

namespace
{
std::vector<float> float_noise(std::size_t count, unsigned seed)
{
    const std::vector<double> samples = test::noise(count, seed);
    std::vector<float> narrowed(samples.size());
    std::transform(samples.begin(), samples.end(), narrowed.begin(), [](double x) { return static_cast<float>(x); });
    return narrowed;
}
} // namespace

int main()
{
    test::TestReport report("dot_products");
    constexpr std::size_t TAPS = 512, WINDOWS = 300;
    const std::vector<float> samples = float_noise(TAPS + WINDOWS, 1);
    const std::vector<float> first = float_noise(TAPS, 2), second = float_noise(TAPS, 3);
    const DotProducts::Kernels<2> kernels{first.data(), second.data()};

    double worst = 0.0;
    bool best_is_wide4 = true;
    for (std::size_t w = 0; w < WINDOWS; ++w)
    {
        const float* window = samples.data() + w;
        const auto y = DotProducts::wide4(kernels, window, TAPS);
        for (std::size_t o = 0; o < 2; ++o)
        {
            double expected = 0.0;
            for (std::size_t k = 0; k < TAPS; ++k)
                expected += static_cast<double>(kernels[o][k]) * window[k];
            worst = std::max(worst, std::fabs(y[o] - expected));
        }
        best_is_wide4 = best_is_wide4 && DotProducts::best(kernels, window, TAPS) == y;
    }
    report.expect(worst < 1e-4, "four floats at a time give the definition");
    report.expect(best_is_wide4, "the best of this processor gives the bits of four floats at a time");

#if GRMS_FLOAT8
    if (CpuFeatures::avx())
    {
        bool same = true;
        for (std::size_t w = 0; w < WINDOWS; ++w)
        {
            const float* window = samples.data() + w;
            for (std::size_t taps = DotProducts::STEP; taps <= TAPS; taps += DotProducts::STEP)
                same = same && DotProducts::wide8(kernels, window, taps) == DotProducts::wide4(kernels, window, taps);
        }
        report.expect(same, "eight floats at a time give the bits of four, at every length");
    }
    else
        std::printf("dot_products: no AVX on this processor, eight floats at a time not tried\n");
#endif
    return report.finish();
}
