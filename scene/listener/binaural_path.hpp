// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// One way from a source to the listener's ears, played on the audio thread: the sound travels (read from the source's
// past at a delay that glides, kit/delay_line.hpp and kit/glide.hpp), then each ear hears it through its response (a
// convolution). The source's past is its owner's: every path of a source reads the one line it is written into. A new
// design (the source or the listener moved) glides in: the delay slides to its new value, which plays the Doppler
// shift, and the responses crossfade, both over scene::PATH_FADE_SECONDS. A path that enters fades in as if it had
// always carried the sound. Allocates nothing.
#pragma once

#include <cmath>
#include <cstddef>

#include "constants/scene.hpp"
#include "kit/delay_line.hpp"
#include "kit/fir_convolver.hpp"
#include "kit/glide.hpp"
#include "models/path_response.hpp"

namespace grms
{
class BinauralPath
{
public:
    void prepare(double sample_rate)
    {
        fade_ = static_cast<int>(std::lround(scene::PATH_FADE_SECONDS * sample_rate));
        delay_.prepare(fade_);
    }

    // the source's past a path at `sample_rate` reads: its delays up to `max_delay` seconds, behind blocks of up to
    // `block` samples, and a response's length behind them (what enter() primes the convolutions with)
    static std::size_t history(double sample_rate, double max_delay, int block)
    {
        return static_cast<std::size_t>(std::ceil(max_delay * sample_rate)) + static_cast<std::size_t>(block) +
               scene::PATH_MAX_TAPS;
    }

    // plays `path` from now on, gliding from the one playing (at once if it is the first)
    void set(const PathResponse& path)
    {
        ears_.set({path.left, path.right}, fade_);
        delay_.set(path.delay);
    }

    // plays `path` from silence (a reflection a new design brings): its delay taken at once, its responses fading in
    // over scene::PATH_FADE_SECONDS, primed with what the path would have carried of the source's past: no step where
    // it starts
    void enter(const PathResponse& path, const DelayLine& source)
    {
        delay_.jump(path.delay);
        ears_.fade_in({path.left, path.right}, fade_);
        // what the path gave `age` samples ago (1 the last): the source `delay` samples before its sample `age - 1` old
        const auto past = [&](std::size_t age) { return static_cast<float>(source.read(path.delay, age - 1)); };
        ears_.prime(past);
    }

    // nothing is heard along the path any more: never set, or faded out to the end
    bool silent() const { return ears_.silent(); }

    // the path fades out to silence over scene::PATH_FADE_SECONDS (a reflection a new design no longer has); its delay
    // stays
    void fade_out()
    {
        ears_.fade_out(fade_);
    }

    // the `count` samples just written into `source` (DelayLine::write), heard: added into each ear
    void render(const DelayLine& source, float* left, float* right, int count)
    {
        for (int n = 0; n < count; ++n)
        {
            const auto age = static_cast<std::size_t>(count - 1 - n);
            const auto arrived = static_cast<float>(source.read(delay_.next(), age));
            const auto heard = ears_.process(arrived);
            left[n] += heard[0];
            right[n] += heard[1];
        }
    }

    void silence()
    {
        ears_.reset();
    }

    // as it was prepared, never set: a path taken again for another image, maybe of another source
    void forget()
    {
        ears_.forget();
        delay_.forget();
    }

private:
    Glide delay_;
    FirConvolver<scene::PATH_MAX_TAPS, 2> ears_; // left, right
    int fade_ = 1;
};
} // namespace grms
