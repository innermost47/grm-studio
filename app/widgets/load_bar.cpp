// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "app/widgets/load_bar.hpp"

#include <algorithm>
#include <cmath>

#include "app/style/typefaces.hpp"
#include "constants/ui/colours.hpp"
#include "constants/ui/load.hpp"
#include "constants/ui/sizes.hpp"
#include "constants/ui/typography.hpp"

namespace grms::ui
{
void LoadBar::show(double load)
{
    load_ = load;
    repaint();
}

void LoadBar::paint(juce::Graphics& g)
{
    auto area = getLocalBounds().toFloat();
    const bool fits = load_ <= 1.0;
    const auto colour = juce::Colour(fits ? colours::ACCENT : colours::REFUSED);
    auto text = area.removeFromTop(area.getHeight() - static_cast<float>(load::BAR_HEIGHT) - spacing::XS);
    g.setFont(Typefaces::get().body(typography::BODY));
    g.setColour(juce::Colour(colours::TEXT_DIM));
    g.drawText(fits ? "what the machine plays of the room" : "more than the machine plays", text,
               juce::Justification::bottomLeft);
    g.setColour(colour);
    g.setFont(Typefaces::get().strong(typography::BODY));
    g.drawText(juce::String(static_cast<int>(std::lround(load_ * 100.0))) + " %", text,
               juce::Justification::bottomRight);
    const auto track = area.withHeight(static_cast<float>(load::BAR_HEIGHT)).withY(area.getBottom() - load::BAR_HEIGHT);
    g.setColour(juce::Colour(colours::RAISED));
    g.fillRoundedRectangle(track, borders::CORNER);
    g.setColour(colour);
    g.fillRoundedRectangle(track.withWidth(track.getWidth() * static_cast<float>(std::clamp(load_, 0.0, 1.0))),
                           borders::CORNER);
}
} // namespace grms::ui
