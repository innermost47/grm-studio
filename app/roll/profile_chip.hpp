// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// A profile drawn as what it writes (Anthony, 17/12/2026: the profiles shown as their curves): the profile applied to
// a blank stretch of feel_roll::PROFILE_SAMPLE (modules/feel/feel_profiles.hpp), the curve of the lane it is filed
// under in its tint, those of the other lanes it writes faint behind it (app/roll/lane_curve.hpp), on the surface of
// every button; its name in its tooltip. Computed from the profile itself, so it always draws what a click writes. It
// never takes the keyboard.
#pragma once

#include <cstddef>
#include <vector>

#include <juce_gui_basics/juce_gui_basics.h>

#include "models/feel/feel_lanes.hpp"
#include "models/feel/feel_profile.hpp"
#include "models/feel/lane_spec.hpp"
#include "modules/feel/feel_instrument.hpp"

namespace grms::ui
{
class ProfileChip : public juce::Button
{
public:
    // `profile` of `instrument`, filed under `lane`, drawn in `tint`
    ProfileChip(const feel::FeelProfile& profile, const feel::FeelInstrument& instrument, std::size_t lane,
                juce::Colour tint);

    // the lanes it writes, its own first
    const std::vector<std::size_t>& written() const { return written_; }

    void paintButton(juce::Graphics& g, bool highlighted, bool down) override;

private:
    std::vector<feel::LaneSpec> specs_;
    feel::FeelLanes sample_;
    std::vector<std::size_t> written_;
    juce::Colour tint_;
};
} // namespace grms::ui
