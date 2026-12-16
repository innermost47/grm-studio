// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// One source's way into its room's network, on the audio thread (models/tail_send.hpp): read from the source's past
// at a delay that glides when the source or the listener moves (kit/delay_line.hpp, kit/glide.hpp), then the send's
// absorption filter, added into the network's input. Allocates nothing.
#pragma once

#include <cmath>
#include <cstddef>

#include "constants/scene.hpp"
#include "kit/delay_line.hpp"
#include "kit/glide.hpp"
#include "models/tail_send.hpp"
#include "modules/reverb/absorption_filter.hpp"

namespace grms
{
class TailInput
{
public:
    void prepare(double sample_rate)
    {
        delay_.prepare(static_cast<int>(std::lround(scene::PATH_FADE_SECONDS * sample_rate)));
    }

    void set(const TailSend& send)
    {
        send_ = send;
        delay_.set(send.delay);
    }

    // the `count` samples just written into `source` (DelayLine::write), added into the network's input
    void render(const DelayLine& source, float* input, int count)
    {
        for (int n = 0; n < count; ++n)
        {
            const double arrived = source.read(delay_.next(), static_cast<std::size_t>(count - 1 - n));
            const double shaped = shape_.process(arrived, send_.shape.pole, send_.shape.eq);
            input[n] += static_cast<float>(send_.shape.gain * shaped);
        }
    }

    void silence() { shape_.reset(); }

    // as prepared, never set: the send of a source that will be another's
    void forget()
    {
        shape_.reset();
        delay_.forget();
        send_ = {};
    }

private:
    Glide delay_;
    AbsorptionFilter shape_;
    TailSend send_;
};
} // namespace grms
