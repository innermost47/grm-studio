// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "app/roll/profile_chip.hpp"

#include <algorithm>

#include "app/roll/lane_curve.hpp"
#include "constants/parts.hpp"
#include "constants/ui/colours.hpp"
#include "constants/ui/feel_roll.hpp"
#include "constants/ui/sizes.hpp"
#include "modules/feel/feel_part.hpp"
#include "modules/feel/feel_profiles.hpp"

namespace grms::ui
{
ProfileChip::ProfileChip(const feel::FeelProfile& profile, const feel::FeelInstrument& instrument, std::size_t lane,
                         juce::Colour tint)
    : juce::Button(profile.name), specs_(instrument.lanes().begin(), instrument.lanes().end()), tint_(tint)
{
    setTooltip(profile.name);
    setWantsKeyboardFocus(false);
    setMouseClickGrabsKeyboardFocus(false);
    const TimeSignature sample = feel_roll::PROFILE_SAMPLE;
    const double beats = sample.numerator * feel_roll::PROFILE_SAMPLE_BARS * parts::QUARTER_NOTE / sample.denominator;
    sample_ = feel::FeelPart::blank(specs_, beats);
    feel::FeelProfiles::apply(sample_, instrument, sample, profile, 0,
                              feel::FeelPart::knot_count(beats));
    written_.push_back(lane);
    for (const feel::LaneRecipe& recipe : profile.recipes)
        if (std::find(written_.begin(), written_.end(), recipe.lane) == written_.end())
            written_.push_back(recipe.lane);
}

void ProfileChip::paintButton(juce::Graphics& g, bool highlighted, bool down)
{
    getLookAndFeel().drawButtonBackground(g, *this, findColour(juce::TextButton::buttonColourId), highlighted, down);
    const juce::Rectangle<float> area = getLocalBounds().toFloat().reduced(spacing::SM, spacing::XS);
    const float alpha = isEnabled() ? 1.0f : opacity::DISABLED;
    // the other lanes it writes behind, faint, then its own
    for (std::size_t i = written_.size(); i-- > 0;)
    {
        const std::size_t lane = written_[i];
        const bool own = i == 0;
        LaneCurve::paint(g, sample_.knots[lane], specs_[lane], area,
                         tint_.withMultipliedAlpha(alpha * (own ? 1.0f : feel_roll::PROFILE_OTHERS)),
                         own ? feel_roll::PROFILE_STROKE : feel_roll::PROFILE_STROKE / 2.0f);
    }
}
} // namespace grms::ui
