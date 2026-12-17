// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "app/roll/lane_profiles.hpp"

#include <algorithm>

#include "constants/ui/feel_roll.hpp"
#include "constants/ui/sizes.hpp"

namespace grms::ui
{
LaneProfiles::LaneProfiles(const std::vector<const feel::FeelProfile*>& profiles,
                           const feel::FeelInstrument& instrument, std::size_t lane, juce::Colour tint)
    : reset_("Reset")
{
    for (std::size_t i = 0; i < profiles.size(); ++i)
    {
        auto& chip = *chips_.emplace_back(std::make_unique<ProfileChip>(*profiles[i], instrument, lane, tint));
        chip.onClick = [this, i] {
            if (on_pick)
                on_pick(i);
        };
        addAndMakeVisible(chip);
    }
    reset_.setTooltip("Bring this lane back to rest on the stretch chosen (the whole part if none)");
    reset_.onClick = [this] {
        if (on_reset)
            on_reset();
    };
    addAndMakeVisible(reset_);
    offer(false);
}

void LaneProfiles::offer(bool offered)
{
    for (auto& chip : chips_)
        chip->setEnabled(offered);
    reset_.setEnabled(offered);
}

std::vector<juce::Rectangle<int>> LaneProfiles::laid(int width) const
{
    std::vector<int> widths{reset_.fitted_width()};
    widths.insert(widths.end(), chips_.size(), feel_roll::PROFILE_WIDTH);
    std::vector<juce::Rectangle<int>> places;
    int x = 0, y = 0;
    for (const int wanted : widths)
    {
        const int w = std::min(width, wanted);
        if (x > 0 && x + w > width) // the next row
        {
            x = 0;
            y += feel_roll::PROFILE_HEIGHT + spacing::SM;
        }
        places.emplace_back(x, y, w, feel_roll::PROFILE_HEIGHT);
        x += w + spacing::SM;
    }
    return places;
}

int LaneProfiles::rows_in(int width) const
{
    return laid(width).back().getY() / (feel_roll::PROFILE_HEIGHT + spacing::SM) + 1;
}

void LaneProfiles::resized()
{
    const auto places = laid(getWidth());
    // the rows centred on the lane's height
    const int top = std::max(0, (getHeight() - places.back().getBottom()) / 2);
    for (std::size_t i = 0; i < chips_.size(); ++i)
        chips_[i]->setBounds(places[i + 1].translated(0, top));
    reset_.setBounds(places.front().translated(0, top));
}
} // namespace grms::ui
