// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "app/widgets/peak_meter.hpp"

#include <algorithm>
#include <iterator>

#include "constants/ui/colours.hpp"
#include "constants/ui/meter.hpp"
#include "constants/ui/sizes.hpp"

namespace grms::ui
{
namespace
{
// the colour of the zone whose top is `db`: under the alignment level, up to the permitted maximum, above it
juce::Colour zone_colour(float db)
{
    if (db <= meter::ALIGNMENT_DBFS)
        return juce::Colour(colours::METER_LOW);
    if (db <= meter::PERMITTED_MAXIMUM_DBFS)
        return juce::Colour(colours::METER_NOMINAL);
    return juce::Colour(colours::METER_HOT);
}
} // namespace

PeakMeter::PeakMeter()
    : frames_(this, [this](double seconds) {
          if (source_)
              feed(source_(), seconds);
      })
{
}

void PeakMeter::feed(std::array<float, 2> peaks, double seconds)
{
    for (std::size_t c = 0; c < channels_.size(); ++c)
        channels_[c].feed(peaks[c], seconds);
    repaint();
}

void PeakMeter::paint(juce::Graphics& g)
{
    auto area = getLocalBounds().toFloat();
    const float gap = static_cast<float>(spacing::XS);
    const float width = static_cast<float>(dimensions::METER_CHANNEL);
    paint_channel(g, area.removeFromLeft(width), channels_[0]);
    area.removeFromLeft(gap);
    paint_channel(g, area.removeFromLeft(width), channels_[1]);
}

void PeakMeter::paint_channel(juce::Graphics& g, juce::Rectangle<float> area, const MeterBallistics& channel) const
{
    auto lamp = area.removeFromTop(static_cast<float>(dimensions::METER_LAMP));
    area.removeFromTop(static_cast<float>(spacing::XS));
    g.setColour(juce::Colour(channel.clipped() ? colours::METER_CLIP : colours::LINE));
    g.fillRect(lamp);

    const auto y_of = [&](float db) {
        return area.getBottom() - MeterBallistics::position(db) * area.getHeight();
    };
    const float edges[] = {meter::FLOOR_DB, meter::ALIGNMENT_DBFS, meter::PERMITTED_MAXIMUM_DBFS, 0.0f};
    for (std::size_t z = 0; z + 1 < std::size(edges); ++z)
    {
        const float top = y_of(edges[z + 1]), bottom = y_of(edges[z]);
        const juce::Colour colour = zone_colour(edges[z + 1]);
        g.setColour(colour.withAlpha(meter::UNLIT_ALPHA));
        g.fillRect(juce::Rectangle<float>(area.getX(), top, area.getWidth(), bottom - top));
        const float lit = std::max(top, y_of(channel.level_db()));
        if (lit < bottom)
        {
            g.setColour(colour);
            g.fillRect(juce::Rectangle<float>(area.getX(), lit, area.getWidth(), bottom - lit));
        }
    }
    if (channel.hold_db() > meter::FLOOR_DB)
    {
        g.setColour(juce::Colour(colours::TEXT));
        g.fillRect(juce::Rectangle<float>(area.getX(), y_of(channel.hold_db()) - 1.0f, area.getWidth(), 2.0f));
    }
}

void PeakMeter::mouseDown(const juce::MouseEvent&)
{
    for (auto& channel : channels_)
        channel.reset_clip();
    repaint();
}

int PeakMeter::preferred_width() { return 2 * dimensions::METER_CHANNEL + spacing::XS; }
} // namespace grms::ui
