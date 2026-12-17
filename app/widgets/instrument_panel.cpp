// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "app/widgets/instrument_panel.hpp"

#include <algorithm>
#include <cmath>
#include <string>
#include <variant>

#include "app/style/typefaces.hpp"
#include "constants/angles.hpp"
#include "constants/ui/colours.hpp"
#include "constants/ui/meter.hpp"
#include "constants/ui/sizes.hpp"
#include "constants/ui/stand.hpp"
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

// the instrument picked, if the session has it
const PlacedInstrument* picked_of(StudioAudio& audio, std::size_t instrument)
{
    const StudioSession* session = audio.session();
    if (session == nullptr || instrument >= session->setup().project.instruments.size())
        return nullptr;
    return &session->setup().project.instruments[instrument];
}
} // namespace

InstrumentPanel::InstrumentPanel(StudioAudio& audio)
    : audio_(audio), ears_db_(meter::FLOOR_DB), frames_(this, [this](double seconds) { advance(seconds); })
{
    addAndMakeVisible(meter_);
}

void InstrumentPanel::pick(std::size_t instrument)
{
    instrument_ = instrument;
    refresh();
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
    if (controls_ != nullptr)
        controls_->advance(seconds);
}

void InstrumentPanel::refresh()
{
    control_kind();
    if (controls_ != nullptr)
        controls_->show(instrument_);
    resized();
    repaint();
}

void InstrumentPanel::control_kind()
{
    const PlacedInstrument* picked = picked_of(audio_, instrument_);
    if (picked == nullptr)
    {
        controls_.reset();
        return;
    }
    // the controls of its kind, kept while it stays of that kind (what is being held stays asked for)
    const bool pan = std::holds_alternative<handpan::HandPanBody>(picked->body);
    if (pan ? hand_pan() != nullptr : didgeridoo() != nullptr)
        return;
    if (pan)
        controls_ = std::make_unique<HandPanControls>(audio_);
    else
        controls_ = std::make_unique<DidgeridooControls>(audio_);
    controls_->on_changed = [this] {
        if (on_changed)
            on_changed();
    };
    addAndMakeVisible(*controls_);
}

void InstrumentPanel::resized()
{
    auto area = getLocalBounds().reduced(spacing::XXL, spacing::XL);
    auto bottom = area.removeFromBottom(std::min(area.getHeight() / 3, dimensions::LEVEL_AREA));
    bottom.removeFromTop(static_cast<int>(typography::SMALL) + spacing::MD);
    meter_.setBounds(bottom.removeFromLeft(PeakMeter::preferred_width()));
    bottom.removeFromLeft(spacing::LG);
    level_ = bottom;

    // under the name and what it is: the controls of its kind, the full width (their names and arrows in the margins)
    area.removeFromTop(static_cast<int>(typography::SMALL + typography::BODY) + spacing::LG + spacing::MD);
    const int controls = controls_ != nullptr ? controls_->preferred_height() : 0;
    if (controls_ != nullptr)
        controls_->setBounds(0, area.getY(), getWidth(), controls);
    place_top_ = area.getY() + controls + spacing::LG;
}

float InstrumentPanel::paint_section(juce::Graphics& g, const juce::String& heading,
                                     const std::vector<std::pair<juce::String, juce::String>>& rows,
                                     float top) const
{
    const auto area = getLocalBounds().toFloat().reduced(spacing::XXL, spacing::XL);
    float y = top;
    g.setColour(juce::Colour(colours::TEXT_DIM));
    g.setFont(Typefaces::get().heading(typography::SMALL));
    g.drawText(heading, juce::Rectangle<float>(area.getX(), y, area.getWidth(), typography::SMALL + spacing::SM),
               juce::Justification::centredLeft);
    y += typography::SMALL + spacing::MD;
    g.setFont(Typefaces::get().body(typography::BODY));
    for (const auto& [name, value] : rows)
    {
        const juce::Rectangle<float> row(area.getX(), y, area.getWidth(), static_cast<float>(stand::VALUE_ROW));
        g.setColour(juce::Colour(colours::TEXT_DIM));
        g.drawText(name, row, juce::Justification::centredLeft);
        g.setColour(juce::Colour(colours::TEXT));
        g.drawText(value, row, juce::Justification::centredRight);
        y += row.getHeight();
    }
    return y - top + spacing::LG;
}

void InstrumentPanel::paint(juce::Graphics& g)
{
    g.fillAll(juce::Colour(colours::PANEL));
    g.setColour(juce::Colour(colours::LINE));
    g.drawVerticalLine(0, 0.0f, static_cast<float>(getHeight()));
    g.drawHorizontalLine(0, 0.0f, static_cast<float>(getWidth()));
    StudioSession* session = audio_.session();
    const PlacedInstrument* pan = picked_of(audio_, instrument_);
    if (session == nullptr || pan == nullptr)
        return;

    const auto area = getLocalBounds().toFloat().reduced(spacing::XXL, spacing::XL);
    float y = area.getY();
    g.setColour(juce::Colour(colours::TEXT_DIM));
    g.setFont(Typefaces::get().heading(typography::SMALL));
    g.drawText(juce::String(pan->name).toUpperCase(),
               juce::Rectangle<float>(area.getX(), y, area.getWidth(), typography::SMALL + spacing::SM),
               juce::Justification::centredLeft);
    y += typography::SMALL + spacing::SM;
    g.setColour(juce::Colour(colours::TEXT));
    g.setFont(Typefaces::get().body(typography::BODY));
    g.drawText((controls_ != nullptr ? controls_->summary() + juce::String::fromUTF8(" \xc2\xb7 ") : juce::String()) +
                   juce::String(static_cast<int>(StudioSession::points_of(pan->body))) + " points" +
                   (session->loaded(instrument_) ? juce::String() : juce::String::fromUTF8(" \xc2\xb7 not played")),
               juce::Rectangle<float>(area.getX(), y, area.getWidth(), typography::BODY + spacing::SM),
               juce::Justification::centredLeft);

    // where it stands, seen from the listener: ahead of them, to their left, how far, which way it faces
    const Pose& listener = session->setup().project.listener;
    const double dx = pan->pose.position.x - listener.position.x, dy = pan->pose.position.y - listener.position.y;
    const double yaw = listener.yaw * angles::RADIANS_PER_DEGREE;
    const double ahead = std::cos(yaw) * dx + std::sin(yaw) * dy, left = -std::sin(yaw) * dx + std::cos(yaw) * dy;
    paint_section(g, "PLACE",
                  {{"ahead of you", metres(ahead)},
                   {left >= 0.0 ? "to your left" : "to your right", metres(std::fabs(left))},
                   {"distance", metres(std::hypot(dx, dy))},
                   {"facing", degrees(pan->pose.yaw)}},
                  static_cast<float>(place_top_));

    g.setColour(juce::Colour(colours::TEXT_DIM));
    g.setFont(Typefaces::get().heading(typography::SMALL));
    const int heading = static_cast<int>(typography::SMALL) + spacing::MD;
    g.drawText("LEVEL", juce::Rectangle<int>(static_cast<int>(area.getX()), meter_.getY() - heading, level_.getRight(),
                                             heading - spacing::XS),
               juce::Justification::centredLeft);
    g.setColour(juce::Colour(colours::TEXT));
    g.setFont(Typefaces::get().body(typography::BODY));
    g.drawText(juce::String(ears_db_, 1) + " dBFS at the ears", level_, juce::Justification::centredLeft);
}
} // namespace grms::ui
