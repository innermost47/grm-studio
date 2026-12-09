// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// A delay that slides to each new value over a fixed time instead of jumping: a moving path plays its Doppler shift,
// never a click. The first value set is taken at once. prepare() allocates; set() and process() allocate nothing.
#pragma once

#include <cstddef>

#include "kit/delay_line.hpp"

namespace grms
{
class GlidingDelay
{
public:
    // delays up to `max_delay` samples, each new one reached in `glide` samples
    void prepare(std::size_t max_delay, int glide)
    {
        line_.prepare(max_delay);
        glide_length_ = glide > 0 ? glide : 1;
        started_ = false;
        remaining_ = 0;
    }

    void set(double delay)
    {
        if (!started_)
        {
            delay_ = delay;
            remaining_ = 0;
            started_ = true;
            return;
        }
        remaining_ = glide_length_;
        step_ = (delay - delay_) / static_cast<double>(glide_length_);
    }

    // writes `x`, reads what was written the current delay ago
    float process(float x)
    {
        line_.write(x);
        if (remaining_ > 0)
        {
            delay_ += step_;
            --remaining_;
        }
        return static_cast<float>(line_.read(delay_));
    }

    void clear() { line_.clear(); }

private:
    DelayLine line_;
    double delay_ = 0.0, step_ = 0.0;
    int glide_length_ = 1, remaining_ = 0;
    bool started_ = false;
};
} // namespace grms
