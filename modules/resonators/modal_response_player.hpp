// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// A response (models/modal_response.hpp) played in time, driven by a flow: each pole an oscillator, the flow held
// over each sample (x <- e^{pT} x + r (e^{pT} - 1) / p u), its output 2 Re(sum of x) + d u + L du/dt. What it gives
// splits in two: what it would give with no flow this sample (history) and what each unit of this sample's flow
// adds (gain), so that a valve whose flow depends on that output (lips, a reed) can solve for it in closed form.
// A new response keeps the oscillators' states when it has as many poles (a tract changing shape while it sounds);
// room reserved for as many poles as a response may have, preparing one never allocates (the audio thread).
#pragma once

#include <complex>
#include <cstddef>
#include <vector>

#include "models/modal_response.hpp"

namespace grms
{
class ModalResponsePlayer
{
public:
    using Complex = std::complex<double>;

    // room for `poles` oscillators
    void reserve(std::size_t poles)
    {
        states_.reserve(poles);
        rotations_.reserve(poles);
        inputs_.reserve(poles);
    }

    void prepare(const ModalResponse& response, double sample_rate)
    {
        const std::size_t poles = response.poles.size();
        if (states_.size() != poles)
            states_.assign(poles, Complex{});
        rotations_.resize(poles);
        inputs_.resize(poles);
        direct_ = response.direct;
        inertia_ = response.proportional * sample_rate;
        gain_ = direct_ + inertia_;
        for (std::size_t n = 0; n < poles; ++n)
        {
            const Complex p = response.poles[n];
            rotations_[n] = std::exp(p / sample_rate);
            inputs_[n] = response.residues[n] * (rotations_[n] - 1.0) / p;
            gain_ += 2.0 * inputs_[n].real();
        }
    }

    // the output if this sample's flow were zero
    double history() const
    {
        double sum = -inertia_ * previous_;
        for (std::size_t n = 0; n < states_.size(); ++n)
            sum += 2.0 * (rotations_[n] * states_[n]).real();
        return sum;
    }

    // what each unit of this sample's flow adds to the output
    double gain() const { return gain_; }

    // advances one sample with this flow: the output, history() + gain() u
    double push(double flow)
    {
        double sum = direct_ * flow + inertia_ * (flow - previous_);
        for (std::size_t n = 0; n < states_.size(); ++n)
        {
            states_[n] = rotations_[n] * states_[n] + inputs_[n] * flow;
            sum += 2.0 * states_[n].real();
        }
        previous_ = flow;
        return sum;
    }

    // oscillator `n`'s state (its part of the output: twice its real part), and a change of it from outside (another
    // body driving this pole), counted from the next sample
    Complex state(std::size_t n) const { return states_[n]; }
    void add(std::size_t n, Complex change) { states_[n] += change; }

    void silence()
    {
        for (Complex& state : states_)
            state = {};
        previous_ = 0.0;
    }

private:
    std::vector<Complex> states_, rotations_, inputs_;
    double gain_ = 0.0;
    double direct_ = 0.0;
    double inertia_ = 0.0;
    double previous_ = 0.0;
};
} // namespace grms
