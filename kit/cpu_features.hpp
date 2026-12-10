// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// What the processor the studio runs on can do beyond what its architecture guarantees, asked once: AVX (eight floats
// at once on x86-64, with the system saving its registers). Code built for every x86-64 uses it only where it is there.
#pragma once

#if defined(__x86_64__) || defined(_M_X64)
#define GRMS_X86_64 1
#if defined(_MSC_VER) && !defined(__clang__)
#include <intrin.h>
#endif
#endif

namespace grms
{
class CpuFeatures
{
public:
    static bool avx()
    {
        static const bool available = detect_avx();
        return available;
    }

private:
    static bool detect_avx()
    {
#if GRMS_X86_64 && defined(_MSC_VER) && !defined(__clang__)
        int registers[4];
        __cpuid(registers, 1);
        constexpr int OSXSAVE = 1 << 27, AVX = 1 << 28;
        if ((registers[2] & OSXSAVE) == 0 || (registers[2] & AVX) == 0)
            return false;
        constexpr unsigned long long XMM_YMM = 0x6; // the system saves both halves of the registers
        return (_xgetbv(0) & XMM_YMM) == XMM_YMM;
#elif GRMS_X86_64
        return __builtin_cpu_supports("avx") != 0; // checks the system's support too
#else
        return false;
#endif
    }
};
} // namespace grms
