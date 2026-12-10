// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// One window of samples against `Outputs` kernels (kit/fir_convolver.hpp): sixteen products in flight per kernel, in
// independent sums, folded in one order. With four floats at a time (kit/float4.hpp) on every machine, with eight
// (kit/float8.hpp) where AVX is there: the same sums laid out side by side, so the same bits either way (ticket 10,
// docs/real-time-budget.md). The window is read once for all the kernels. `taps` is a whole number of STEP.
#pragma once

#include <array>
#include <cstddef>

#include "kit/cpu_features.hpp"
#include "kit/float4.hpp"
#include "kit/float8.hpp"

namespace grms
{
class DotProducts
{
public:
    static constexpr std::size_t STEP = 16;

    template <std::size_t Outputs> using Kernels = std::array<const float*, Outputs>;
    template <std::size_t Outputs> using Samples = std::array<float, Outputs>;

    // the widest this processor allows
    template <std::size_t Outputs>
    static Samples<Outputs> best(const Kernels<Outputs>& kernels, const float* window, std::size_t taps)
    {
#if GRMS_FLOAT8
        if (CpuFeatures::avx())
            return wide8(kernels, window, taps);
#endif
        return wide4(kernels, window, taps);
    }

    template <std::size_t Outputs>
    static Samples<Outputs> wide4(const Kernels<Outputs>& kernels, const float* window, std::size_t taps)
    {
        std::array<std::array<Float4, 4>, Outputs> sums; // zeros
        for (std::size_t k = 0; k < taps; k += STEP)
        {
            const Float4 w0 = Float4::load(window + k), w1 = Float4::load(window + k + 4);
            const Float4 w2 = Float4::load(window + k + 8), w3 = Float4::load(window + k + 12);
            for (std::size_t o = 0; o < Outputs; ++o)
            {
                const float* kernel = kernels[o] + k;
                sums[o][0] = sums[o][0] + Float4::load(kernel) * w0;
                sums[o][1] = sums[o][1] + Float4::load(kernel + 4) * w1;
                sums[o][2] = sums[o][2] + Float4::load(kernel + 8) * w2;
                sums[o][3] = sums[o][3] + Float4::load(kernel + 12) * w3;
            }
        }
        Samples<Outputs> y;
        for (std::size_t o = 0; o < Outputs; ++o)
            y[o] = ((sums[o][0] + sums[o][1]) + (sums[o][2] + sums[o][3])).sum();
        return y;
    }

#if GRMS_FLOAT8
    // sums [0 | 1] and [2 | 3] of wide4(), eight lanes each; call only where CpuFeatures::avx()
    template <std::size_t Outputs>
    GRMS_AVX static Samples<Outputs> wide8(const Kernels<Outputs>& kernels, const float* window, std::size_t taps)
    {
        std::array<Float8, Outputs> low, high; // zeros
        for (std::size_t k = 0; k < taps; k += STEP)
        {
            const Float8 w01 = Float8::load(window + k), w23 = Float8::load(window + k + 8);
            for (std::size_t o = 0; o < Outputs; ++o)
            {
                low[o] = low[o] + Float8::load(kernels[o] + k) * w01;
                high[o] = high[o] + Float8::load(kernels[o] + k + 8) * w23;
            }
        }
        Samples<Outputs> y;
        for (std::size_t o = 0; o < Outputs; ++o)
            y[o] = Float8::sum_halves(low[o], high[o]);
        _mm256_zeroupper(); // the code around may be SSE: no penalty switching back
        return y;
    }
#endif
};
} // namespace grms
