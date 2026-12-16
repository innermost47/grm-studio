// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// A value that slides to each new target over a fixed number of steps instead of jumping: a path's delay, whose slide
// plays the Doppler shift of a moving source or listener, never a click. The first target is taken at once; jump()
// takes one at once (a path that starts, unheard until now). Allocates nothing.
#pragma once

namespace grms
{
class Glide
{
public:
    // each new target reached in `steps` steps
    void prepare(int steps)
    {
        steps_ = steps > 0 ? steps : 1;
        started_ = false;
        remaining_ = 0;
    }

    void set(double target)
    {
        if (!started_)
        {
            jump(target);
            return;
        }
        remaining_ = steps_;
        step_ = (target - value_) / static_cast<double>(steps_);
    }

    // as if no target had been taken yet: the next one is taken at once
    void forget()
    {
        started_ = false;
        remaining_ = 0;
    }

    void jump(double value)
    {
        value_ = value;
        remaining_ = 0;
        started_ = true;
    }

    // one step: the value after it
    double next()
    {
        if (remaining_ > 0)
        {
            value_ += step_;
            --remaining_;
        }
        return value_;
    }

private:
    double value_ = 0.0, step_ = 0.0;
    int steps_ = 1, remaining_ = 0;
    bool started_ = false;
};
} // namespace grms
