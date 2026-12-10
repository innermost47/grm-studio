// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// One input convolved sample by sample with `Outputs` responses, without latency (from GRM Guitar): a path's two ears,
// or one output of the room's network heard by both ears. The outputs share the input's history, read once for all of
// them. New responses crossfade in from the ones playing. Ones that come during a fade wait for it to end (only the
// newest wait): replacing a fade halfway would jump from the mix heard to another. Responses can also fade in from
// silence, or fade out to it. Up to MaxTaps taps, held in place: nothing is allocated.
//
// The products are summed sixteen at a time in independent registers (kit/float4.hpp), in one order on every machine:
// a sum in sequence waits for each add before the next, sixteen in flight do not (ticket 10, docs/real-time-budget.md).
// Responses are padded with zeros to a whole number of sixteen taps.
#pragma once

#include <algorithm>
#include <array>
#include <cstddef>
#include <span>

#include "kit/float4.hpp"

namespace grms
{
template <std::size_t MaxTaps, std::size_t Outputs> class FirConvolver
{
public:
    // the taps summed at once: four registers of four floats
    static constexpr std::size_t STEP = 16;
    static_assert(MaxTaps % STEP == 0 && MaxTaps > 0, "a convolver holds whole steps of taps");
    static_assert(Outputs > 0);

    using Responses = std::array<std::span<const float>, Outputs>;
    using Samples = std::array<float, Outputs>;

    // plays `responses` (their first MaxTaps taps), crossfading from the ones playing over `fade` samples; the first
    // responses, or ones of another length, start at once
    void set(const Responses& responses, int fade)
    {
        const std::size_t taps = padded(responses);
        if (taps == 0)
            return;
        if (taps != taps_)
        {
            taps_ = taps;
            load(playing_, responses);
            fade_ = 0;
            waiting_ = false;
            reset();
            return;
        }
        load(next_, responses);
        wait(fade);
    }

    // plays `responses`, crossfading over `fade` samples from the ones playing, or from silence when none are
    void fade_in(const Responses& responses, int fade)
    {
        const std::size_t taps = padded(responses);
        if (taps == 0)
            return;
        if (taps != taps_)
        {
            taps_ = taps;
            clear(playing_);
            fade_ = 0;
            waiting_ = false;
            reset();
        }
        load(next_, responses);
        wait(fade);
    }

    // fades the responses playing out to silence over `fade` samples, as set() would to responses of zeros
    void fade_out(int fade)
    {
        if (taps_ == 0)
            return;
        clear(next_);
        wait(fade);
    }

    // the input history set as if the convolver had been fed all along: past(age) the input `age` samples ago, 1 the
    // last (a path that starts mid-sound hears the sound that came before, instead of a step)
    template <class Past> void prime(Past&& past)
    {
        if (taps_ == 0)
            return;
        // the next sample is written at 0 and the window starts at 1: position k holds the input taps_ - k ago
        at_ = 0;
        for (std::size_t k = 1; k < taps_; ++k)
            history_[k] = history_[k + taps_] = past(taps_ - k);
    }

    // nothing is heard any more, nor will be until responses are set: never set, or faded out to the end
    bool silent() const { return taps_ == 0 || (fade_ == 0 && !waiting_ && zero_[playing_]); }

    void reset()
    {
        history_.fill(0.0f);
        at_ = 0;
    }

    // `x` heard through each response
    Samples process(float x)
    {
        if (taps_ == 0)
            return {};
        history_[at_] = history_[at_ + taps_] = x;
        at_ = at_ + 1 == taps_ ? 0 : at_ + 1;
        const float* window = history_.data() + at_;
        Samples y = dot(kernels_[playing_], window);
        if (fade_ > 0)
        {
            const float g = static_cast<float>(fade_) / static_cast<float>(fade_length_); // the old ones' share
            const Samples old = dot(kernels_[fading_], window);
            for (std::size_t o = 0; o < Outputs; ++o)
                y[o] += g * (old[o] - y[o]);
            if (--fade_ == 0 && waiting_)
                start_fade();
        }
        return y;
    }

private:
    using Kernel = std::array<float, MaxTaps>;
    using Kernels = std::array<Kernel, Outputs>;

    // the taps the longest of `responses` takes, up to MaxTaps, rounded up to a whole step
    static std::size_t padded(const Responses& responses)
    {
        std::size_t taps = 0;
        for (const std::span<const float> response : responses)
            taps = std::max(taps, std::min(response.size(), MaxTaps));
        return (taps + STEP - 1) / STEP * STEP;
    }

    // the responses loaded in `next_` wait to fade in over `fade` samples; at once when no fade is under way
    void wait(int fade)
    {
        next_fade_ = std::max(1, fade);
        waiting_ = true;
        if (fade_ == 0)
            start_fade();
    }

    // the waiting responses start playing; the ones playing fade out
    void start_fade()
    {
        fading_ = playing_;
        playing_ = next_;
        next_ = 3 - fading_ - playing_; // the slot neither uses
        fade_length_ = next_fade_;
        fade_ = fade_length_;
        waiting_ = false;
    }

    // reversed over taps_: the newest sample meets the first tap, the padding the oldest samples
    void load(std::size_t slot, const Responses& responses)
    {
        for (std::size_t o = 0; o < Outputs; ++o)
        {
            Kernel& kernel = kernels_[slot][o];
            kernel.fill(0.0f);
            const std::size_t taps = std::min(responses[o].size(), taps_);
            for (std::size_t k = 0; k < taps; ++k)
                kernel[taps_ - 1 - k] = responses[o][k];
        }
        zero_[slot] = false;
    }

    void clear(std::size_t slot)
    {
        for (Kernel& kernel : kernels_[slot])
            kernel.fill(0.0f);
        zero_[slot] = true;
    }

    Samples dot(const Kernels& kernels, const float* window) const
    {
        std::array<std::array<Float4, 4>, Outputs> sums; // zeros
        for (std::size_t k = 0; k < taps_; k += STEP)
        {
            const Float4 w0 = Float4::load(window + k), w1 = Float4::load(window + k + 4);
            const Float4 w2 = Float4::load(window + k + 8), w3 = Float4::load(window + k + 12);
            for (std::size_t o = 0; o < Outputs; ++o)
            {
                const float* kernel = kernels[o].data() + k;
                sums[o][0] = sums[o][0] + Float4::load(kernel) * w0;
                sums[o][1] = sums[o][1] + Float4::load(kernel + 4) * w1;
                sums[o][2] = sums[o][2] + Float4::load(kernel + 8) * w2;
                sums[o][3] = sums[o][3] + Float4::load(kernel + 12) * w3;
            }
        }
        Samples y;
        for (std::size_t o = 0; o < Outputs; ++o)
            y[o] = ((sums[o][0] + sums[o][1]) + (sums[o][2] + sums[o][3])).sum();
        return y;
    }

    std::array<Kernels, 3> kernels_{};           // playing, fading out, waiting
    std::array<bool, 3> zero_{true, true, true}; // the slot holds the silence fade_out() loaded
    std::array<float, 2 * MaxTaps> history_{};   // the last taps_ samples twice: one window, never wrapped
    std::size_t taps_ = 0, at_ = 0;
    std::size_t playing_ = 0, fading_ = 1, next_ = 2;
    int fade_ = 0, fade_length_ = 1, next_fade_ = 1;
    bool waiting_ = false;
};
} // namespace grms
