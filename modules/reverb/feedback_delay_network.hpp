// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// Sixteen-line feedback delay network (GRM Monolith's): orthogonal Hadamard feedback, the input diffused by four
// all-passes, a decay all-pass in each line, every delay losing per band what the room's reverberation time takes
// (models/tail_network.hpp). Linear: nothing clips in its loop. Its two outputs are the two reverberations r1 and r2
// of [MF09] (constants/room_tail.hpp): the input signs times two different Walsh rows, orthogonal and of equal norm,
// so they are uncorrelated and carry the same energy. Allocated by prepare(), never on the audio thread.
#pragma once

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>

#include "constants/room_tail.hpp"
#include "models/tail_network.hpp"
#include "modules/reverb/absorbent_allpass.hpp"
#include "modules/reverb/absorbent_delay.hpp"
#include "modules/reverb/allpass_diffuser.hpp"

namespace grms
{
class FeedbackDelayNetwork
{
public:
    using Lengths = std::array<int, room_tail::LINES>;

    struct Outputs
    {
        double first = 0.0, second = 0.0; // r1, r2
    };

    // a diffuser's delay at this sample rate ([D97]'s are given at 29 761 Hz)
    static int diffuser_delay(std::size_t diffuser, double sample_rate)
    {
        return static_cast<int>(
            std::lround(room_tail::DIFFUSER_DELAYS[diffuser] * sample_rate / room_tail::DIFFUSER_REFERENCE_RATE));
    }

    // how late the input reaches the lines: the input diffusers' delays (an all-pass delays by its length on average)
    static int input_delay(double sample_rate)
    {
        int delay = 0;
        for (std::size_t d = 0; d < room_tail::DIFFUSERS; ++d)
            delay += diffuser_delay(d, sample_rate);
        return delay;
    }

    // allocates every delay for the longest it will hold, then silences the network
    void prepare(double sample_rate, int line_capacity, const Lengths& decay_capacities)
    {
        for (std::size_t i = 0; i < room_tail::LINES; ++i)
        {
            lines_[i].prepare(line_capacity, room_tail::MIN_SMOOTHED_LENGTH);
            decays_[i].prepare(decay_capacities[i]);
        }
        for (std::size_t d = 0; d < room_tail::DIFFUSERS; ++d)
            diffusers_[d].prepare(diffuser_delay(d, sample_rate));
        reset();
    }

    void apply(const TailNetwork& network) { network_ = network; }

    // silences the network without allocating
    void reset()
    {
        for (std::size_t i = 0; i < room_tail::LINES; ++i)
        {
            lines_[i].reset(network_.line_lengths[i], network_.losses[i].gain);
            decays_[i].reset(network_.decay_lengths[i], network_.decay_losses[i].gain);
        }
        for (auto& d : diffusers_)
            d.reset();
    }

    Outputs process(double input)
    {
        double diffused = input;
        for (std::size_t d = 0; d < room_tail::DIFFUSERS; ++d)
            diffused = diffusers_[d].process(diffused, network_.diffuser_gains[d]);

        Values read{};
        for (std::size_t i = 0; i < room_tail::LINES; ++i)
        {
            const double lost = lines_[i].read(network_.line_lengths[i], network_.losses[i]);
            read[i] = decays_[i].process(lost, network_.decay_lengths[i], room_tail::DECAY_DIFFUSER_GAIN,
                                         network_.decay_losses[i]);
        }
        Values fed = read;
        hadamard(fed);

        Outputs out;
        for (std::size_t i = 0; i < room_tail::LINES; ++i)
        {
            out.first += input_sign(i) * walsh_sign(room_tail::FIRST_OUTPUT_ROW, i) * read[i];
            out.second += input_sign(i) * walsh_sign(room_tail::SECOND_OUTPUT_ROW, i) * read[i];
            lines_[i].write(fed[i] + input_sign(i) * room_tail::INPUT_GAIN * diffused);
        }
        return out;
    }

private:
    using Values = std::array<double, room_tail::LINES>;

    static constexpr int parity(std::size_t bits)
    {
        int odd = 0;
        for (; bits != 0; bits &= bits - 1)
            odd ^= 1;
        return odd;
    }

    // row `row` of the 16 x 16 Sylvester Hadamard matrix, at column k
    static constexpr double walsh_sign(std::size_t row, std::size_t k) { return parity(row & k) != 0 ? -1.0 : 1.0; }

    // v (x) v with v = (1, 1, 1, -1), an eigenvector of the normalised 4 x 4 Hadamard matrix, so of H16 = H4 (x) H4
    // too: the input stays evenly spread over the lines at every recirculation
    static constexpr double input_sign(std::size_t k)
    {
        constexpr std::array<double, 4> v{1.0, 1.0, 1.0, -1.0};
        return v[k >> 2] * v[k & 3];
    }

    // in-place fast Walsh-Hadamard transform, normalised (orthogonal: energy preserving)
    static void hadamard(Values& y)
    {
        for (std::size_t half = 1; half < room_tail::LINES; half *= 2)
            for (std::size_t start = 0; start < room_tail::LINES; start += 2 * half)
                for (std::size_t j = start; j < start + half; ++j)
                {
                    const double a = y[j], b = y[j + half];
                    y[j] = a + b;
                    y[j + half] = a - b;
                }
        for (double& v : y)
            v *= room_tail::INPUT_GAIN; // 1 / sqrt(16)
    }

    TailNetwork network_;
    std::array<AbsorbentDelay, room_tail::LINES> lines_;
    std::array<AbsorbentAllpass, room_tail::LINES> decays_;
    std::array<AllpassDiffuser, room_tail::DIFFUSERS> diffusers_;
};
} // namespace grms
