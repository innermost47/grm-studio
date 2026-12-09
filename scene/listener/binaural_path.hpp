// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// One way from a source to the listener's ears, played on the audio thread: the sound travels (a delay that glides,
// kit/gliding_delay.hpp), then each ear hears it through its response (a convolution). A new design (the source or the
// listener moved) glides in: the delay slides to its new value, which plays the Doppler shift, and the responses
// crossfade, both over scene::PATH_FADE_SECONDS. prepare() allocates; set() and render() allocate nothing.
#pragma once

#include <cmath>
#include <cstddef>

#include "constants/scene.hpp"
#include "kit/fir_convolver.hpp"
#include "kit/gliding_delay.hpp"
#include "models/path_response.hpp"

namespace grms
{
class BinauralPath
{
public:
    // a path at `sample_rate` whose delay never exceeds `max_delay` seconds
    void prepare(double sample_rate, double max_delay)
    {
        fade_ = static_cast<int>(std::lround(scene::PATH_FADE_SECONDS * sample_rate));
        delay_.prepare(static_cast<std::size_t>(std::ceil(max_delay * sample_rate)) + 1, fade_);
    }

    // plays `path` from now on, gliding from the one playing
    void set(const PathResponse& path)
    {
        left_.set(path.left, fade_);
        right_.set(path.right, fade_);
        delay_.set(path.delay);
    }

    // the path fades out to silence over scene::PATH_FADE_SECONDS (a reflection a new design no longer has); its delay
    // stays
    void fade_out()
    {
        left_.fade_out(fade_);
        right_.fade_out(fade_);
    }

    // the source's `count` samples, heard: added into each ear
    void render(const float* source, float* left, float* right, int count)
    {
        for (int n = 0; n < count; ++n)
        {
            const float arrived = delay_.process(source[n]);
            left[n] += left_.process(arrived);
            right[n] += right_.process(arrived);
        }
    }

    void silence()
    {
        delay_.clear();
        left_.reset();
        right_.reset();
    }

private:
    GlidingDelay delay_;
    FirConvolver<scene::PATH_MAX_TAPS> left_, right_;
    int fade_ = 1;
};
} // namespace grms
