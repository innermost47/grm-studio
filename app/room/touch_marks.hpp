// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// What the instruments of the room show of the notes played on them (without JUCE): each strike for a moment after its
// hand struck (or the gesture refused), each finger laid for as long as it lies, as the players told them
// (models/played_touch.hpp). The same for every instrument: what a strike or a finger looks like is each figure's.
#pragma once

#include <algorithm>
#include <vector>

#include "constants/ui/room_view.hpp"
#include "models/played_touch.hpp"
#include "models/ui/finger_mark.hpp"
#include "models/ui/strike_mark.hpp"

namespace grms::ui
{
class TouchMarks
{
public:
    // a touch told `age` seconds after it was played: a strike too old to show is passed over, a finger laid or
    // lifted always counts
    void take(const PlayedTouch& touch, double age)
    {
        if (touch.kind == TouchKind::lift)
        {
            std::erase_if(fingers_, [&](const FingerMark& f) {
                return f.instrument == touch.instrument && f.note == touch.note;
            });
            return;
        }
        if (touch.kind == TouchKind::strike || touch.refused)
        {
            if (age < room_view::STRIKE_SECONDS)
                strikes_.push_back({touch.instrument, touch.note, touch.point, touch.velocity, touch.hand,
                                    touch.refused, std::max(0.0, age)});
            return;
        }
        if (touch.kind != TouchKind::rest || !touch.hand)
            return;
        const auto laid = std::find_if(fingers_.begin(), fingers_.end(), [&](const FingerMark& f) {
            return f.instrument == touch.instrument && f.note == touch.note && f.hand == *touch.hand;
        });
        const FingerMark finger{touch.instrument, touch.note, touch.point, *touch.hand, touch.force};
        if (laid != fingers_.end())
            *laid = finger; // it slides, or presses differently
        else
            fingers_.push_back(finger);
    }

    // `elapsed` seconds on: the strikes age, those past showing forgotten
    void advance(double elapsed)
    {
        for (StrikeMark& s : strikes_)
            s.age += elapsed;
        std::erase_if(strikes_, [](const StrikeMark& s) { return s.age >= room_view::STRIKE_SECONDS; });
    }

    // nothing shown (another session)
    void clear()
    {
        strikes_.clear();
        fingers_.clear();
    }

    const std::vector<StrikeMark>& strikes() const { return strikes_; }
    const std::vector<FingerMark>& fingers() const { return fingers_; }

private:
    std::vector<StrikeMark> strikes_; // the oldest first
    std::vector<FingerMark> fingers_;
};
} // namespace grms::ui
