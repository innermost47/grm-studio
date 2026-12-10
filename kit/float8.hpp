// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// Eight floats computed at once with AVX, on x86-64 only, and only where kit/cpu_features.hpp finds it: code using it
// is marked GRMS_AVX. Its two halves are two Float4 (kit/float4.hpp), lane for lane: sums laid out as two Float4
// accumulators side by side, and folded by sum_halves(), give the bits the Float4 code gives. Separate multiplies and
// adds, never fused.
#pragma once

#include "kit/cpu_features.hpp"

#if GRMS_X86_64
#define GRMS_FLOAT8 1
#include <immintrin.h>
#if defined(__GNUC__) || defined(__clang__)
#define GRMS_AVX __attribute__((target("avx")))
#else
#define GRMS_AVX
#endif

namespace grms
{
class Float8
{
public:
    GRMS_AVX Float8() : v_(_mm256_setzero_ps()) {}

    GRMS_AVX static Float8 load(const float* p) { return Float8(_mm256_loadu_ps(p)); }
    GRMS_AVX friend Float8 operator+(Float8 a, Float8 b) { return Float8(_mm256_add_ps(a.v_, b.v_)); }
    GRMS_AVX friend Float8 operator*(Float8 a, Float8 b) { return Float8(_mm256_mul_ps(a.v_, b.v_)); }

    // a = [s0 | s1], b = [s2 | s3] (each half four lanes): ((s0 + s1) + (s2 + s3)).sum() of Float4, the same bits
    GRMS_AVX static float sum_halves(Float8 a, Float8 b)
    {
        const __m128 s01 = _mm_add_ps(_mm256_castps256_ps128(a.v_), _mm256_extractf128_ps(a.v_, 1));
        const __m128 s23 = _mm_add_ps(_mm256_castps256_ps128(b.v_), _mm256_extractf128_ps(b.v_, 1));
        float lanes[4];
        _mm_storeu_ps(lanes, _mm_add_ps(s01, s23));
        return (lanes[0] + lanes[1]) + (lanes[2] + lanes[3]);
    }

private:
    GRMS_AVX explicit Float8(__m256 v) : v_(v) {}
    __m256 v_;
};
} // namespace grms
#endif
