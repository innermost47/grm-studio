// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// A delay that loses, at every frequency, what its length takes in the room (Jot's absorbent delay [JC91]): read at a
// smoothed, fractional length, through its loss for one pass. Lengths and gains glide, so the solver may change them
// while it runs. Allocated by prepare(), never on the audio thread. Ported from GRM Monolith.
#pragma once

#include <algorithm>
#include <cstddef>
#include <vector>

#include "constants/room_tail.hpp"
#include "models/absorption_settings.hpp"
#include "modules/reverb/absorption_filter.hpp"

namespace grms
{
class AbsorbentDelay
{
public:
    // holds lengths within [shortest, capacity]
    void prepare(int capacity, double shortest)
    {
        buffer_.assign(static_cast<std::size_t>(std::max(capacity, static_cast<int>(shortest))) +
                           room_tail::LINE_MARGIN,
                       0.0);
        shortest_ = shortest;
        reset(shortest, 0.0);
    }

    // silences the delay and sets its glides at these values, without allocating
    void reset(double length, double loss_gain)
    {
        std::fill(buffer_.begin(), buffer_.end(), 0.0);
        position_ = 0;
        length_ = length;
        gain_ = loss_gain;
        filter_.reset();
    }

    // the sample written `length` samples ago, through its loss; once per sample, before write()
    double read(double length, const AbsorptionSettings& loss)
    {
        const int size = static_cast<int>(buffer_.size());
        const double target = std::clamp(length, shortest_, static_cast<double>(size - 2));
        length_ += room_tail::LINE_LENGTH_SMOOTHING * (target - length_);

        const int whole = static_cast<int>(length_);
        const double fraction = length_ - whole;
        int newer = position_ - whole;
        if (newer < 0)
            newer += size;
        const int older = newer == 0 ? size - 1 : newer - 1;
        const double tap = buffer_[static_cast<std::size_t>(newer)] * (1.0 - fraction) +
                           buffer_[static_cast<std::size_t>(older)] * fraction;

        gain_ += room_tail::LOSS_SMOOTHING * (loss.gain - gain_);
        return gain_ * filter_.process(tap, loss.pole, loss.eq);
    }

    void write(double x)
    {
        buffer_[static_cast<std::size_t>(position_)] = x;
        position_ = (position_ + 1) % static_cast<int>(buffer_.size());
    }

private:
    std::vector<double> buffer_;
    int position_ = 0;
    double shortest_ = 1.0;
    double length_ = 0.0;
    double gain_ = 0.0;
    AbsorptionFilter filter_;
};
} // namespace grms
