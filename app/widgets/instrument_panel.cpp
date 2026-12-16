// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "app/widgets/instrument_panel.hpp"

#include <algorithm>
#include <cmath>

#include "app/style/typefaces.hpp"
#include "constants/angles.hpp"
#include "instruments/handpan/scale_finder.hpp"
#include "constants/ui/colours.hpp"
#include "constants/ui/meter.hpp"
#include "constants/ui/sizes.hpp"
#include "constants/ui/typography.hpp"

namespace grms::ui
{
namespace
{
juce::String metres(double value) { return juce::String(value, 2) + " m"; }

juce::String degrees(double value)
{
    return juce::String(static_cast<int>(std::lround(std::remainder(value, 360.0)))) + juce::String::fromUTF8("\xc2\xb0");
}
} // namespace

InstrumentPanel::InstrumentPanel(StudioAudio& audio)
    : audio_(audio), ears_db_(meter::FLOOR_DB), frames_(this, [this](double seconds) { advance(seconds); })
{
    addAndMakeVisible(meter_);
}

void InstrumentPanel::advance(double seconds)
{
    const auto elapsed = static_cast<float>(last_frame_ > 0.0 ? seconds - last_frame_ : 0.0);
    last_frame_ = seconds;
    const std::array<float, 2> peaks = audio_.ear_peaks();
    meter_.feed(peaks, seconds);
    const float peak = std::max(peaks[0], peaks[1]);
    const float db = peak > 0.0f ? 20.0f * std::log10(peak) : meter::FLOOR_DB;
    ears_db_ = std::max({db, ears_db_ - meter::FALL_DB_PER_SECOND * elapsed, meter::FLOOR_DB});
    repaint(level_);
}

void InstrumentPanel::refresh() { repaint(); }

void InstrumentPanel::resized()
{
    auto area = getLocalBounds().reduced(spacing::XXL);
    auto bottom = area.removeFromBottom(area.getHeight() / 3);
    bottom.removeFromTop(static_cast<int>(typography::SMALL) + spacing::MD);
    meter_.setBounds(bottom.removeFromLeft(PeakMeter::preferred_width()));
    bottom.removeFromLeft(spacing::LG);
    level_ = bottom;
}

float InstrumentPanel::paint_section(juce::Graphics& g, const juce::String& heading,
                                     const std::vector<std::pair<juce::String, juce::String>>& rows,
                                     float top) const
{
    const auto area = getLocalBounds().toFloat().reduced(spacing::XXL);
    float y = top;
    g.setColour(juce::Colour(colours::TEXT_DIM));
    g.setFont(Typefaces::get().heading(typography::SMALL));
    g.drawText(heading, juce::Rectangle<float>(area.getX(), y, area.getWidth(), typography::SMALL + spacing::SM),
               juce::Justification::centredLeft);
    y += typography::SMALL + spacing::LG;
    g.setFont(Typefaces::get().body(typography::BODY));
    for (const auto& [name, value] : rows)
    {
        const juce::Rectangle<float> row(area.getX(), y, area.getWidth(), typography::BODY + spacing::MD);
        g.setColour(juce::Colour(colours::TEXT_DIM));
        g.drawText(name, row, juce::Justification::centredLeft);
        g.setColour(juce::Colour(colours::TEXT));
        g.drawText(value, row, juce::Justification::centredRight);
        y += row.getHeight() + spacing::SM;
    }
    return y - top + spacing::XL;
}

void InstrumentPanel::paint(juce::Graphics& g)
{
    g.fillAll(juce::Colour(colours::PANEL));
    g.setColour(juce::Colour(colours::LINE));
    g.drawVerticalLine(0, 0.0f, static_cast<float>(getHeight()));
    StudioSession* session = audio_.session();
    if (session == nullptr || instrument_ >= session->setup().project.hand_pans.size())
        return;

    const auto area = getLocalBounds().toFloat().reduced(spacing::XXL);
    const handpan::PlacedHandPan& pan = session->setup().project.hand_pans[instrument_];
    float y = area.getY();
    g.setColour(juce::Colour(colours::TEXT_DIM));
    g.setFont(Typefaces::get().heading(typography::SMALL));
    g.drawText("HAND PAN", juce::Rectangle<float>(area.getX(), y, area.getWidth(), typography::SMALL + spacing::SM),
               juce::Justification::centredLeft);
    y += typography::SMALL + spacing::MD;
    const std::string found = handpan::ScaleFinder::name(pan.settings.notes);
    const juce::String scale = found.empty() ? juce::String("custom scale") : juce::String(found);
    g.setColour(juce::Colour(colours::TEXT));
    g.setFont(Typefaces::get().body(typography::HEADING));
    g.drawText(scale + juce::String::fromUTF8("  \xc2\xb7  steel, ") + juce::String(pan.settings.notes.size()) +
                   " fields, " + juce::String(pan.settings.notes.size() + 1) + " points",
               juce::Rectangle<float>(area.getX(), y, area.getWidth(), typography::HEADING + spacing::SM),
               juce::Justification::centredLeft);
    y += typography::HEADING + spacing::XXL;

    // where it stands, seen from the listener: ahead of them, to their left, how high, which way it faces
    const Pose& listener = session->setup().project.listener;
    const double dx = pan.pose.position.x - listener.position.x, dy = pan.pose.position.y - listener.position.y;
    const double yaw = listener.yaw * angles::RADIANS_PER_DEGREE;
    const double ahead = std::cos(yaw) * dx + std::sin(yaw) * dy, left = -std::sin(yaw) * dx + std::cos(yaw) * dy;
    y += paint_section(g, "PLACE",
                       {{"ahead of you", metres(ahead)},
                        {left >= 0.0 ? "to your left" : "to your right", metres(std::fabs(left))},
                        {"height", metres(pan.pose.position.z)},
                        {"distance", metres(std::hypot(dx, dy))},
                        {"facing", degrees(pan.pose.yaw)}},
                       y);

    std::size_t paths = 0;
    if (const auto scene = session->scene())
        for (const SourceDesign& source : scene->sources)
            paths += source.paths.size();
    paint_section(g, "HEARD IN THE ROOM",
                  {{"radiating points", juce::String(pan.settings.notes.size() + 1)},
                   {"paths to your ears", juce::String(paths)}},
                  y);

    const auto level_heading = getLocalBounds().reduced(spacing::XXL).removeFromBottom(getHeight() / 3);
    g.setColour(juce::Colour(colours::TEXT_DIM));
    g.setFont(Typefaces::get().heading(typography::SMALL));
    g.drawText("LEVEL", level_heading.withHeight(static_cast<int>(typography::SMALL) + spacing::SM),
               juce::Justification::centredLeft);
    g.setColour(juce::Colour(colours::TEXT));
    g.setFont(Typefaces::get().body(typography::BODY));
    g.drawText(juce::String(ears_db_, 1) + " dBFS at the ears", level_, juce::Justification::centredLeft);
}
} // namespace grms::ui
