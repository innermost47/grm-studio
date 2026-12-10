// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "app/widgets/conductor_panel.hpp"

#include "constants/ui/colours.hpp"
#include "constants/ui/conductor.hpp"
#include "constants/ui/sizes.hpp"

namespace grms::ui
{
ConductorPanel::ConductorPanel(StudioAudio& audio) : transport_(audio), strip_(audio)
{
    transport_.on_loop = [this] { strip_.refresh(); };
    addAndMakeVisible(transport_);
    addAndMakeVisible(strip_);
}

void ConductorPanel::refresh()
{
    transport_.refresh();
    strip_.refresh();
}

void ConductorPanel::advance(double seconds)
{
    transport_.advance(seconds);
    strip_.advance(seconds);
}

void ConductorPanel::paint(juce::Graphics& g)
{
    g.fillAll(juce::Colour(colours::WINDOW));
    g.setColour(juce::Colour(colours::LINE));
    g.drawHorizontalLine(0, 0.0f, static_cast<float>(getWidth()));
    g.drawVerticalLine(conductor::TRANSPORT_WIDTH, 0.0f, static_cast<float>(getHeight()));
}

void ConductorPanel::resized()
{
    auto area = getLocalBounds();
    transport_.setBounds(area.removeFromLeft(conductor::TRANSPORT_WIDTH));
    strip_.setBounds(area.reduced(spacing::LG).withTrimmedBottom(-spacing::LG + spacing::XS));
}
} // namespace grms::ui
