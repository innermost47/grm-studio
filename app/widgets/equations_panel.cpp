// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "app/widgets/equations_panel.hpp"

#include "app/style/assets.hpp"
#include "constants/ui/colours.hpp"
#include "constants/ui/sizes.hpp"

namespace grms::ui
{
EquationsPanel::EquationsPanel()
{
    if (const auto xml = Assets::svg("grm-equations.svg"))
        equations_ = juce::Drawable::createFromSVG(*xml);
    if (equations_ != nullptr)
        equations_->replaceColour(juce::Colours::black, juce::Colour(colours::TEXT));
}

void EquationsPanel::paint(juce::Graphics& g)
{
    if (equations_ != nullptr)
        equations_->drawWithin(g, getLocalBounds().toFloat().reduced(static_cast<float>(spacing::LG)),
                               juce::RectanglePlacement::centred, opacity::EQUATIONS);
}
} // namespace grms::ui
