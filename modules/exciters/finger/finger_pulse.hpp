// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// One finger's force on the body, sounding: an impact (models/finger_impact.hpp) stretched over its contact, heard
// through a residual filter when the body's modes already play the force below its highest mode, from where the body
// sits between the channels, or from the body it struck (one of several an instrument radiates from).
#pragma once

#include <algorithm>
#include <cmath>
#include <cstddef>

#include "constants/finger.hpp"
#include "kit/biquad.hpp"
#include "models/biquad_coefficients.hpp"
#include "models/finger_impact.hpp"

namespace grms
{
class FingerPulse
{
public:
    // a finger lands: `impact`'s force stretched over `length` samples, heard through `residual` (none: the whole
    // force) for `tail` samples more once the finger has left, on `body`. `impact` must outlive the pulse; `residual`
    // is copied: the model it came from may be replaced, and freed, while the pulse still rings
    void start(int length, const FingerImpact* impact, const BiquadCoefficients* residual, int tail, double left_gain,
               double right_gain, int body)
    {
        *this = {};
        length_ = length;
        end_ = length + (residual != nullptr ? tail : 0);
        impact_ = impact;
        filtered_ = residual != nullptr;
        if (residual != nullptr)
            residual_ = *residual;
        left_gain_ = left_gain;
        right_gain_ = right_gain;
        body_ = body;
    }

    // the samples it still sounds
    int remaining() const { return end_ - position_; }

    // the force heard during this sample (N), then one sample on
    double next()
    {
        const double f = position_ < length_ ? force_at(position_) : 0.0;
        const double heard = filtered_ ? filter_.process(residual_, f) : f;
        ++position_;
        return heard;
    }

    // where the finger landed between the channels, and on which body
    double left_gain() const { return left_gain_; }
    double right_gain() const { return right_gain_; }
    int body() const { return body_; }

private:
    // the impact's force at the middle of sample `n`, read between its points (each point the middle of its stretch;
    // the ends held)
    double force_at(int n) const
    {
        const double at = (n + 0.5) * finger::IMPACT_POINTS / length_ - 0.5;
        const int below = static_cast<int>(std::floor(at));
        const double share = at - below;
        const auto point = [&](int i) {
            return impact_->force[static_cast<std::size_t>(std::clamp(i, 0, finger::IMPACT_POINTS - 1))];
        };
        return point(below) + share * (point(below + 1) - point(below));
    }

    int position_ = 0, length_ = 0, end_ = 0, body_ = 0;
    const FingerImpact* impact_ = nullptr;
    double left_gain_ = 1.0, right_gain_ = 1.0;
    bool filtered_ = false;
    BiquadCoefficients residual_;
    Biquad filter_;
};
} // namespace grms
