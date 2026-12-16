// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// A wheel's or a touchpad's scroll, cut into gestures (GRM Hand Pan v0.2.3): a swipe, however hard, is one gesture,
// its inertia included. The roll moves a bar a gesture, so that a hard swipe never runs past the next bar and swipes
// in a row are each taken, without waiting for the first to settle. A new gesture starts after a pause, when the
// direction turns, or when the deltas, having fallen (the inertia of the swipe before), rise again (a finger swiping
// anew). A gesture asks for its bar as soon as its deltas add up to a threshold. Without JUCE.
#pragma once

#include <algorithm>
#include <cmath>
#include <limits>

#include "constants/ui/roll.hpp"

namespace grms::ui
{
class WheelGestures
{
public:
    // a wheel event of `delta` at `time_ms`: +1 or -1 when a new gesture asks for a bar that way, 0 otherwise
    int feed(double delta, double time_ms)
    {
        const double magnitude = std::fabs(delta);
        if (magnitude == 0.0)
            return 0;
        const int direction = delta > 0.0 ? 1 : -1;
        const bool paused = time_ms - last_ms_ > roll::WHEEL_GESTURE_GAP_MS;
        last_ms_ = time_ms;
        const bool fallen = peak_ > 0.0 && trough_ * roll::WHEEL_GESTURE_RISE <= peak_;
        const bool risen = fired_ && fallen && magnitude >= trough_ * roll::WHEEL_GESTURE_RISE;
        if (paused || direction != direction_ || risen)
            start(direction);

        if (magnitude >= peak_)
            peak_ = trough_ = magnitude;
        else
            trough_ = std::min(trough_, magnitude);

        if (fired_)
            return 0;
        accumulated_ += magnitude;
        if (accumulated_ < roll::WHEEL_GESTURE_THRESHOLD)
            return 0;
        fired_ = true;
        return direction;
    }

private:
    void start(int direction)
    {
        direction_ = direction;
        fired_ = false;
        accumulated_ = peak_ = trough_ = 0.0;
    }

    double last_ms_ = -std::numeric_limits<double>::infinity();
    int direction_ = 0;
    bool fired_ = false;       // this gesture has had its bar
    double accumulated_ = 0.0; // the deltas of this gesture, until its bar
    double peak_ = 0.0;        // the biggest delta of this gesture
    double trough_ = 0.0;      // the smallest delta since that peak
};
} // namespace grms::ui
