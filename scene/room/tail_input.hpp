// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// One source's way into its room's network, on the audio thread (models/tail_send.hpp): a delay that glides when the
// source or the listener moves, then the send's absorption filter, added into the network's input. prepare()
// allocates; set() and render() allocate nothing.
#pragma once

#include <cmath>
#include <cstddef>

#include "constants/scene.hpp"
#include "kit/gliding_delay.hpp"
#include "models/tail_send.hpp"
#include "modules/reverb/absorption_filter.hpp"

namespace grms
{
class TailInput
{
public:
    // a send whose delay never exceeds `max_delay` seconds
    void prepare(double sample_rate, double max_delay)
    {
        delay_.prepare(static_cast<std::size_t>(std::ceil(max_delay * sample_rate)) + 1,
                       static_cast<int>(std::lround(scene::PATH_FADE_SECONDS * sample_rate)));
    }

    void set(const TailSend& send)
    {
        send_ = send;
        delay_.set(send.delay);
    }

    // the source's `count` samples, added into the network's input
    void render(const float* source, float* input, int count)
    {
        for (int n = 0; n < count; ++n)
        {
            const double shaped = shape_.process(delay_.process(source[n]), send_.shape.pole, send_.shape.eq);
            input[n] += static_cast<float>(send_.shape.gain * shaped);
        }
    }

    void silence()
    {
        delay_.clear();
        shape_.reset();
    }

private:
    GlidingDelay delay_;
    AbsorptionFilter shape_;
    TailSend send_;
};
} // namespace grms
