// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// A lane's profiles, beside it on the roll (Anthony, 17/12/2026: the profiles filed by lane, in front of each lane,
// drawn as their curves): Reset first (app/widgets/chip_button.hpp), which brings the lane back to rest on the stretch
// chosen (the whole part when none), then a chip each showing what it writes (app/roll/profile_chip.hpp), in rows that wrap; all offered
// while a part is shown. They never take the keyboard from the roll.
#pragma once

#include <cstddef>
#include <functional>
#include <memory>
#include <vector>

#include <juce_gui_basics/juce_gui_basics.h>

#include "app/roll/profile_chip.hpp"
#include "app/widgets/chip_button.hpp"

namespace grms::ui
{
class LaneProfiles : public juce::Component
{
public:
    // `profiles` of `instrument`, filed under `lane`, drawn in `tint`
    LaneProfiles(const std::vector<const feel::FeelProfile*>& profiles, const feel::FeelInstrument& instrument,
                 std::size_t lane, juce::Colour tint);

    // profile `index` (of this lane's) picked; the lane reset
    std::function<void(std::size_t)> on_pick;
    std::function<void()> on_reset;

    // the buttons offered or not (a part shown or not)
    void offer(bool offered);
    bool offered() const { return reset_.isEnabled(); }
    // the rows its buttons take, laid in `width`
    int rows_in(int width) const;
    // profile `index`'s chip, and Reset
    ProfileChip& chip(std::size_t index) { return *chips_[index]; }
    ChipButton& reset() { return reset_; }

    void resized() override;

private:
    // where each chip goes in `width`, Reset first, then the chips, rows from the top
    std::vector<juce::Rectangle<int>> laid(int width) const;

    std::vector<std::unique_ptr<ProfileChip>> chips_;
    ChipButton reset_;
};
} // namespace grms::ui
