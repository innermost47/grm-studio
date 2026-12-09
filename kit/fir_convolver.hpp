// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// A response convolved sample by sample, without latency (from GRM Guitar): a new response crossfades in from the one
// playing. A response that comes during a fade waits for it to end (only the newest waits): replacing a fade halfway
// would jump from the mix heard to another. Up to MaxTaps taps, held in place: nothing is allocated. This is the
// zero-latency head every partitioned convolution starts with; a longer tail, by FFT, comes only if the real-time
// budget asks for it (ticket 10).
#pragma once

#include <algorithm>
#include <array>
#include <cstddef>
#include <span>

namespace grms
{
template <std::size_t MaxTaps> class FirConvolver
{
public:
    // plays `response` (its first MaxTaps taps), crossfading from the one playing over `fade` samples; the first
    // response, or one of another length, starts at once
    void set(std::span<const float> response, int fade)
    {
        const std::size_t taps = std::min(response.size(), MaxTaps);
        if (taps == 0)
            return;
        if (taps_ == 0 || taps != taps_)
        {
            load(playing_, response, taps);
            taps_ = taps;
            fade_ = 0;
            waiting_ = false;
            reset();
            return;
        }
        load(next_, response, taps);
        wait(fade);
    }

    // fades the response playing out to silence over `fade` samples, as set() would to a response of zeros
    void fade_out(int fade)
    {
        if (taps_ == 0)
            return;
        kernels_[next_].fill(0.0f);
        wait(fade);
    }

    void reset()
    {
        history_.fill(0.0f);
        at_ = 0;
    }

    float process(float x)
    {
        if (taps_ == 0)
            return 0.0f;
        history_[at_] = history_[at_ + taps_] = x;
        at_ = at_ + 1 == taps_ ? 0 : at_ + 1;
        const float* window = history_.data() + at_;
        float y = dot(kernels_[playing_].data(), window);
        if (fade_ > 0)
        {
            const float g = static_cast<float>(fade_) / static_cast<float>(fade_length_); // the old one's share
            y += g * (dot(kernels_[fading_].data(), window) - y);
            if (--fade_ == 0 && waiting_)
                start_fade();
        }
        return y;
    }

private:
    // the response loaded in `next_` waits to fade in over `fade` samples; at once when no fade is under way
    void wait(int fade)
    {
        next_fade_ = std::max(1, fade);
        waiting_ = true;
        if (fade_ == 0)
            start_fade();
    }

    // the waiting response starts playing; the one playing fades out
    void start_fade()
    {
        fading_ = playing_;
        playing_ = next_;
        next_ = 3 - fading_ - playing_; // the slot neither uses
        fade_length_ = next_fade_;
        fade_ = fade_length_;
        waiting_ = false;
    }

    void load(std::size_t slot, std::span<const float> response, std::size_t taps)
    {
        for (std::size_t k = 0; k < taps; ++k) // reversed: the newest sample meets the first tap
            kernels_[slot][k] = response[taps - 1 - k];
    }

    float dot(const float* kernel, const float* window) const
    {
        float sum = 0.0f;
        for (std::size_t k = 0; k < taps_; ++k)
            sum += kernel[k] * window[k];
        return sum;
    }

    std::array<std::array<float, MaxTaps>, 3> kernels_{}; // playing, fading out, waiting
    std::array<float, 2 * MaxTaps> history_{};             // the last taps_ samples twice: one window, never wrapped
    std::size_t taps_ = 0, at_ = 0;
    std::size_t playing_ = 0, fading_ = 1, next_ = 2;
    int fade_ = 0, fade_length_ = 1, next_fade_ = 1;
    bool waiting_ = false;
};
} // namespace grms
