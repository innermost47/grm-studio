// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// What one channel of a level meter shows, from the sample peaks it is fed with the time they were read
// (constants/ui/meter.hpp): it rises at once to a new peak and falls at a peak programme meter's rate; a mark holds
// the highest peak for a while, then falls the same way; a sample at full scale or above lights the clip lamp until it
// is reset. Without JUCE.
#pragma once

#include <algorithm>
#include <cmath>
#include <optional>

#include "constants/ui/meter.hpp"

namespace grms::ui
{
class MeterBallistics
{
public:
    // the highest absolute sample since the last call, read at `seconds` (a clock that only goes forward)
    void feed(float peak, double seconds)
    {
        const float elapsed = last_ ? static_cast<float>(seconds - *last_) : 0.0f;
        last_ = seconds;
        const float fallen = elapsed * meter::FALL_DB_PER_SECOND;
        const float level = decibels(peak);

        level_ = std::max(level, level_ - fallen);
        if (level >= hold_)
        {
            hold_ = level;
            held_since_ = seconds;
        }
        else if (seconds - held_since_ > meter::HOLD_SECONDS)
            hold_ = std::max(level_, hold_ - fallen);
        clipped_ = clipped_ || peak >= 1.0f;
    }

    void reset_clip() { clipped_ = false; }

    float level_db() const { return level_; } // what the bar shows, dBFS, never under the floor
    float hold_db() const { return hold_; }   // the mark of the highest recent peak
    bool clipped() const { return clipped_; }

    // where `db` sits on the scale, 0 at the floor, 1 at full scale
    static float position(float db)
    {
        return std::clamp((db - meter::FLOOR_DB) / -meter::FLOOR_DB, 0.0f, 1.0f);
    }

private:
    static float decibels(float peak)
    {
        return peak > 0.0f ? std::max(20.0f * std::log10(peak), meter::FLOOR_DB) : meter::FLOOR_DB;
    }

    std::optional<double> last_;
    double held_since_ = 0.0;
    float level_ = meter::FLOOR_DB;
    float hold_ = meter::FLOOR_DB;
    bool clipped_ = false;
};
} // namespace grms::ui
