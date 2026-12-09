// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// One way from a source to the listener's ears, played on the audio thread: the sound travels (a delay line), then
// each ear hears it through its response (a convolution). A new design (the source or the listener moved) glides in:
// the delay slides to its new value, which plays the Doppler shift, and the responses crossfade, both over
// scene::PATH_FADE_SECONDS. prepare() allocates; set() and render() allocate nothing.
#pragma once

#include <cmath>
#include <cstddef>

#include "constants/scene.hpp"
#include "kit/delay_line.hpp"
#include "kit/fir_convolver.hpp"
#include "models/path_response.hpp"

namespace grms
{
class BinauralPath
{
public:
    // a path at `sample_rate` whose delay never exceeds `max_delay` seconds
    void prepare(double sample_rate, double max_delay)
    {
        line_.prepare(static_cast<std::size_t>(std::ceil(max_delay * sample_rate)) + 1);
        fade_ = static_cast<int>(std::lround(scene::PATH_FADE_SECONDS * sample_rate));
        started_ = false;
    }

    // plays `path` from now on, gliding from the one playing
    void set(const PathResponse& path)
    {
        left_.set(path.left, fade_);
        right_.set(path.right, fade_);
        if (!started_)
        {
            delay_ = path.delay;
            glide_ = 0;
            started_ = true;
            return;
        }
        glide_ = fade_;
        step_ = (path.delay - delay_) / static_cast<double>(fade_);
    }

    // the source's `count` samples, heard: added into each ear
    void render(const float* source, float* left, float* right, int count)
    {
        for (int n = 0; n < count; ++n)
        {
            line_.write(source[n]);
            if (glide_ > 0)
            {
                delay_ += step_;
                --glide_;
            }
            const auto arrived = static_cast<float>(line_.read(delay_));
            left[n] += left_.process(arrived);
            right[n] += right_.process(arrived);
        }
    }

    void silence()
    {
        line_.clear();
        left_.reset();
        right_.reset();
    }

private:
    DelayLine line_;
    FirConvolver<scene::PATH_MAX_TAPS> left_, right_;
    double delay_ = 0.0, step_ = 0.0;
    int fade_ = 1, glide_ = 0;
    bool started_ = false;
};
} // namespace grms
