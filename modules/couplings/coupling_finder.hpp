// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// Which modes of different bodies sing together: every pair that exchanges at least `min_exchange` of its amplitude
// (two oscillators detuned by dw and coupled at g exchange 2g / sqrt(4g^2 + dw^2)), the strongest first when there are
// more than the audio thread holds. Over one sample, a pair exchanges energy as two weakly coupled oscillators do:
// their complex amplitudes turn into each other by g / sample rate (ModalBank::exchange). The bodies may be the fields
// of one instrument or the instruments of a scene.
#pragma once

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <numbers>
#include <vector>

#include "models/mode_couplings.hpp"

namespace grms
{
// `bodies` holds the mode frequencies (Hz) of each body; `coupling_rate` is g (1/s)
template <std::size_t Capacity>
ModeCouplings<Capacity> find_couplings(const std::vector<std::vector<double>>& bodies, double coupling_rate,
                                       double min_exchange, double sample_rate)
{
    struct Candidate
    {
        ModeCoupling coupling;
        double exchange; // the share of amplitude the pair exchanges
    };
    std::vector<Candidate> candidates;
    if (coupling_rate > 0.0)
        for (std::size_t a = 0; a < bodies.size(); ++a)
            for (std::size_t b = a + 1; b < bodies.size(); ++b)
                for (std::size_t m = 0; m < bodies[a].size(); ++m)
                    for (std::size_t n = 0; n < bodies[b].size(); ++n)
                    {
                        const double dw = 2.0 * std::numbers::pi * (bodies[a][m] - bodies[b][n]);
                        const double exchange =
                            2.0 * coupling_rate / std::sqrt(4.0 * coupling_rate * coupling_rate + dw * dw);
                        if (exchange >= min_exchange)
                            candidates.push_back(
                                {{static_cast<int>(a), static_cast<int>(m), static_cast<int>(b), static_cast<int>(n),
                                  1.0, 0.0},
                                 exchange});
                    }
    std::sort(candidates.begin(), candidates.end(),
              [](const Candidate& x, const Candidate& y) { return x.exchange > y.exchange; });

    const double angle = coupling_rate / sample_rate;
    ModeCouplings<Capacity> couplings;
    couplings.count = static_cast<int>(std::min(candidates.size(), Capacity));
    for (std::size_t i = 0; i < static_cast<std::size_t>(couplings.count); ++i)
    {
        ModeCoupling c = candidates[i].coupling;
        c.cos_angle = std::cos(angle);
        c.sin_angle = std::sin(angle);
        couplings.pairs[i] = c;
    }
    return couplings;
}
} // namespace grms
