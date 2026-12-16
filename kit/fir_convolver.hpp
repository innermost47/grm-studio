// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// One input convolved sample by sample with `Outputs` responses, without latency (from GRM Guitar): a path's two ears,
// or one output of the room's network heard by both ears. The outputs share the input's history, read once for all of
// them. New responses crossfade in from the ones playing. Ones that come during a fade wait for it to end (only the
// newest wait): replacing a fade halfway would jump from the mix heard to another. Responses can also fade in from
// silence, or fade out to it. Up to MaxTaps taps, held in place: nothing is allocated.
//
// Each sample is convolved once, fading or not: two convolutions per sample would double a path's cost for as long as
// it fades, which is all the time the listener or a source moves (ticket 13). A fade from silence or to it convolves
// the one response heard and scales it, at each sample's linear gain: exact. A fade between two responses mixes them
// instead of their outputs: every GAIN_STEP samples the kernel heard is set between the old and the new at the mean of
// those samples' linear gains (the mix costs 1 / GAIN_STEP of a convolution per sample); a 20 ms fade at 48 kHz takes
// 240 steps of 0.4 % of the difference between two responses of one path. Four samples is the longest step the click
// tests of the moving scenes allow with their margin (tests/test_moving_scene.cpp, test_binaural_path.cpp).
//
// The products are summed sixteen at a time in independent sums (kit/dot_products.hpp), in one order on every machine:
// a sum in sequence waits for each add before the next, sixteen in flight do not (ticket 10, docs/real-time-budget.md).
// Responses are padded with zeros to a whole number of sixteen taps.
#pragma once

#include <algorithm>
#include <array>
#include <cstddef>
#include <span>

#include "kit/dot_products.hpp"
#include "kit/float4.hpp"

namespace grms
{
template <std::size_t MaxTaps, std::size_t Outputs> class FirConvolver
{
public:
    // the taps summed at once (kit/dot_products.hpp)
    static constexpr std::size_t STEP = DotProducts::STEP;
    // the samples a fade's gain holds before the kernel heard is mixed again
    static constexpr int GAIN_STEP = 4;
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

    // as it was made: no responses, nothing heard, nothing to fade (a convolver used again for another sound)
    void forget()
    {
        zero_.fill(true);
        taps_ = 0;
        playing_ = 0;
        fading_ = 1;
        next_ = 2;
        fade_ = 0;
        fade_length_ = 1;
        next_fade_ = 1;
        step_left_ = 0;
        waiting_ = false;
        reset();
    }

    // `x` heard through each response
    Samples process(float x)
    {
        if (taps_ == 0)
            return {};
        history_[at_] = history_[at_ + taps_] = x;
        at_ = at_ + 1 == taps_ ? 0 : at_ + 1;
        const float* window = history_.data() + at_;
        if (fade_ == 0)
            return dot(kernels_[playing_], window);
        const float g = static_cast<float>(fade_) / static_cast<float>(fade_length_); // the old ones' share
        Samples y;
        if (zero_[fading_] || zero_[playing_])
        {
            // from silence, or to it: one response heard, scaled
            const bool rising = zero_[fading_];
            y = dot(kernels_[rising ? playing_ : fading_], window);
            const float gain = rising ? 1.0f - g : g;
            for (float& sample : y)
                sample *= gain;
        }
        else
        {
            if (step_left_ == 0)
                mix();
            y = dot(mixed_, window);
            --step_left_;
        }
        if (--fade_ == 0 && waiting_)
            start_fade();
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

    // the kernel heard for the next step of the fade: the old ones' share is the mean of its samples' linear gains
    void mix()
    {
        const int length = std::min(GAIN_STEP, fade_);
        const float g = (static_cast<float>(fade_) - 0.5f * static_cast<float>(length - 1)) /
                        static_cast<float>(fade_length_);
        const Float4 old_share = Float4::splat(g), new_share = Float4::splat(1.0f - g);
        for (std::size_t o = 0; o < Outputs; ++o)
        {
            const float* old = kernels_[fading_][o].data();
            const float* heard = kernels_[playing_][o].data();
            float* mixed = mixed_[o].data();
            for (std::size_t k = 0; k < taps_; k += 4) // taps_ is a whole number of STEP, itself of four
                (Float4::load(heard + k) * new_share + Float4::load(old + k) * old_share).store(mixed + k);
        }
        step_left_ = length;
    }

    // the waiting responses start playing; the ones playing fade out
    void start_fade()
    {
        step_left_ = 0;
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
        DotProducts::Kernels<Outputs> pointers;
        for (std::size_t o = 0; o < Outputs; ++o)
            pointers[o] = kernels[o].data();
        return DotProducts::best(pointers, window, taps_);
    }

    std::array<Kernels, 3> kernels_{};           // playing, fading out, waiting
    Kernels mixed_{};                            // heard during a fade, mixed every GAIN_STEP samples
    std::array<bool, 3> zero_{true, true, true}; // the slot holds the silence fade_out() loaded
    std::array<float, 2 * MaxTaps> history_{};   // the last taps_ samples twice: one window, never wrapped
    std::size_t taps_ = 0, at_ = 0;
    std::size_t playing_ = 0, fading_ = 1, next_ = 2;
    int fade_ = 0, fade_length_ = 1, next_fade_ = 1, step_left_ = 0;
    bool waiting_ = false;
};
} // namespace grms
