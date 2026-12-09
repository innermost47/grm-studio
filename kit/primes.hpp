// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// Prime numbers for delay lengths: distinct primes are mutually prime, so the echoes of the delays they set never
// coincide.
#pragma once

namespace grms
{
class Primes
{
public:
    static bool is_prime(int n)
    {
        if (n < 2)
            return false;
        for (int d = 2; d * d <= n; ++d)
            if (n % d == 0)
                return false;
        return true;
    }

    // the smallest prime at or above n
    static int next(int n)
    {
        while (!is_prime(n))
            ++n;
        return n;
    }
};
} // namespace grms
