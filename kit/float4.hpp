// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// Four floats computed at once: SSE2 on x86-64 (always there), NEON on ARM64 (always there), four plain floats
// elsewhere. Only separate multiplies and adds (never fused): every machine rounds the same way, so a sum written with
// Float4 gives the same bits on all of them. Loads and stores need no alignment.
#pragma once

#if defined(__SSE2__) || defined(_M_X64) || (defined(_M_IX86_FP) && _M_IX86_FP >= 2)
#define GRMS_FLOAT4_SSE2 1
#include <emmintrin.h>
#elif defined(__ARM_NEON) || defined(_M_ARM64)
#define GRMS_FLOAT4_NEON 1
#include <arm_neon.h>
#else
#include <array>
#endif

namespace grms
{
class Float4
{
public:
    Float4() : Float4(zero()) {}

    static Float4 zero()
    {
#if GRMS_FLOAT4_SSE2
        return Float4(_mm_setzero_ps());
#elif GRMS_FLOAT4_NEON
        return Float4(vdupq_n_f32(0.0f));
#else
        return Float4(Lanes{0.0f, 0.0f, 0.0f, 0.0f});
#endif
    }

    // `x` in the four lanes
    static Float4 splat(float x)
    {
#if GRMS_FLOAT4_SSE2
        return Float4(_mm_set1_ps(x));
#elif GRMS_FLOAT4_NEON
        return Float4(vdupq_n_f32(x));
#else
        return Float4(Lanes{x, x, x, x});
#endif
    }

    static Float4 load(const float* p)
    {
#if GRMS_FLOAT4_SSE2
        return Float4(_mm_loadu_ps(p));
#elif GRMS_FLOAT4_NEON
        return Float4(vld1q_f32(p));
#else
        return Float4(Lanes{p[0], p[1], p[2], p[3]});
#endif
    }

    void store(float* p) const
    {
#if GRMS_FLOAT4_SSE2
        _mm_storeu_ps(p, v_);
#elif GRMS_FLOAT4_NEON
        vst1q_f32(p, v_);
#else
        for (int i = 0; i < 4; ++i)
            p[i] = v_[i];
#endif
    }

    friend Float4 operator+(Float4 a, Float4 b)
    {
#if GRMS_FLOAT4_SSE2
        return Float4(_mm_add_ps(a.v_, b.v_));
#elif GRMS_FLOAT4_NEON
        return Float4(vaddq_f32(a.v_, b.v_));
#else
        return Float4(Lanes{a.v_[0] + b.v_[0], a.v_[1] + b.v_[1], a.v_[2] + b.v_[2], a.v_[3] + b.v_[3]});
#endif
    }

    friend Float4 operator*(Float4 a, Float4 b)
    {
#if GRMS_FLOAT4_SSE2
        return Float4(_mm_mul_ps(a.v_, b.v_));
#elif GRMS_FLOAT4_NEON
        return Float4(vmulq_f32(a.v_, b.v_));
#else
        return Float4(Lanes{a.v_[0] * b.v_[0], a.v_[1] * b.v_[1], a.v_[2] * b.v_[2], a.v_[3] * b.v_[3]});
#endif
    }

    // the four lanes summed in one order on every machine: (0 + 1) + (2 + 3)
    float sum() const
    {
        float lanes[4];
        store(lanes);
        return (lanes[0] + lanes[1]) + (lanes[2] + lanes[3]);
    }

private:
#if GRMS_FLOAT4_SSE2
    using Lanes = __m128;
#elif GRMS_FLOAT4_NEON
    using Lanes = float32x4_t;
#else
    using Lanes = std::array<float, 4>;
#endif
    explicit Float4(Lanes v) : v_(v) {}
    Lanes v_;
};
} // namespace grms
