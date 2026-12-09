// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// Schroeder all-pass (z^-M - g) / (1 - g z^-M): flat magnitude, smeared phase. In series, they turn an impulse into a
// dense burst before it reaches a reverberation network. Allocated by prepare(), never on the audio thread. Ported
// from GRM Monolith.
#pragma once

#include <algorithm>
#include <cstddef>
#include <vector>

namespace grms
{
class AllpassDiffuser
{
public:
    void prepare(int delay)
    {
        buffer_.assign(static_cast<std::size_t>(std::max(1, delay)), 0.0);
        reset();
    }

    void reset()
    {
        std::fill(buffer_.begin(), buffer_.end(), 0.0);
        position_ = 0;
    }

    double process(double x, double gain)
    {
        const double delayed = buffer_[position_];
        const double fed = x + gain * delayed;
        buffer_[position_] = fed;
        position_ = (position_ + 1) % buffer_.size();
        return delayed - gain * fed;
    }

private:
    std::vector<double> buffer_;
    std::size_t position_ = 0;
};
} // namespace grms
