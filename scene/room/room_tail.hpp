// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// A room's late reverberation at the listener's ears, on the audio thread: the sources' sends
// (scene/room/tail_input.hpp) summed, shaped by the room (models/tail_shape.hpp), into one network
// (modules/reverb/feedback_delay_network.hpp), its two outputs r1, r2 through the four ear filters of the head ([MF09],
// models/tail_ears.hpp). The tail of a diffuse field is the same whichever way the listener looks: it never changes
// with the head's turns. prepare() allocates; the rest allocates nothing.
#pragma once

#include <array>
#include <cmath>
#include <cstddef>

#include "constants/room_tail.hpp"
#include "constants/scene.hpp"
#include "kit/fir_convolver.hpp"
#include "models/air_conditions.hpp"
#include "models/tail_ears.hpp"
#include "models/tail_network.hpp"
#include "models/tail_shape.hpp"
#include "modules/reverb/absorption_filter.hpp"
#include "modules/reverb/feedback_delay_network.hpp"
#include "scene/room/tail_delays.hpp"

namespace grms
{
class RoomTail
{
public:
    // a network able to become the largest room (scene/room/tail_delays.hpp)
    void prepare(double sample_rate, const AirConditions& air)
    {
        const TailDelays::Capacities capacities = TailDelays::capacities(sample_rate, air);
        network_.prepare(sample_rate, capacities.line, capacities.decays);
        fade_ = static_cast<int>(std::lround(scene::PATH_FADE_SECONDS * sample_rate));
        started_ = false;
    }

    // a room's design: the first is taken at once, the next ones' delays and losses glide from the one playing
    void set(const TailNetwork& network)
    {
        network_.apply(network);
        if (!started_)
            network_.reset();
        started_ = true;
    }

    void set(const TailShape& shape) { shape_ = shape; }

    void set(const TailEars& ears)
    {
        first_left_.set(ears.first_left, fade_);
        second_left_.set(ears.second_left, fade_);
        first_right_.set(ears.first_right, fade_);
        second_right_.set(ears.second_right, fade_);
    }

    // the network's `count` input samples (the sources' sends), heard: added into each ear
    void render(const float* input, float* left, float* right, int count)
    {
        for (int n = 0; n < count; ++n)
        {
            double shaped = input[n];
            for (std::size_t s = 0; s < shape_.count; ++s)
                shaped = shape_.stage.gain * stages_[s].process(shaped, shape_.stage.pole, shape_.stage.eq);
            const FeedbackDelayNetwork::Outputs r = network_.process(shaped);
            const auto first = static_cast<float>(r.first), second = static_cast<float>(r.second);
            left[n] += first_left_.process(first) + second_left_.process(second);
            right[n] += first_right_.process(first) + second_right_.process(second);
        }
    }

    void silence()
    {
        for (AbsorptionFilter& stage : stages_)
            stage.reset();
        network_.reset();
        first_left_.reset();
        second_left_.reset();
        first_right_.reset();
        second_right_.reset();
    }

private:
    TailShape shape_;
    std::array<AbsorptionFilter, room_tail::MAX_SHAPE_STAGES> stages_;
    FeedbackDelayNetwork network_;
    FirConvolver<scene::PATH_MAX_TAPS> first_left_, second_left_, first_right_, second_right_;
    int fade_ = 1;
    bool started_ = false;
};
} // namespace grms
