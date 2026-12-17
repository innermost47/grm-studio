// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "app/roll/lane_painter.hpp"

#include <algorithm>
#include <cmath>

#include "app/style/typefaces.hpp"
#include "constants/feel.hpp"
#include "constants/parts.hpp"
#include "constants/ui/colours.hpp"
#include "constants/ui/feel_roll.hpp"
#include "constants/ui/sizes.hpp"
#include "constants/ui/typography.hpp"
#include "modules/feel/feel_curve.hpp"

namespace grms::ui
{
LanePainter::LanePainter(juce::Rectangle<float> area, std::size_t lanes, double beats, TimeSignature signature)
    : count_(lanes), beats_(beats), signature_(signature)
{
    ruler_ = area.removeFromTop(static_cast<float>(feel_roll::RULER));
    names_ = area.removeFromLeft(static_cast<float>(feel_roll::NAMES));
    ruler_.removeFromLeft(static_cast<float>(feel_roll::NAMES));
    lanes_ = area;
    const float gaps = static_cast<float>(feel_roll::LANE_GAP) * static_cast<float>(lanes > 0 ? lanes - 1 : 0);
    lane_height_ = lanes > 0 ? std::max(0.0f, (area.getHeight() - gaps) / static_cast<float>(lanes)) : 0.0f;
}

float LanePainter::x_of(double beat) const
{
    return lanes_.getX() + static_cast<float>(beats_ > 0.0 ? beat / beats_ : 0.0) * lanes_.getWidth();
}

double LanePainter::beat_at(float x) const
{
    const double share = lanes_.getWidth() > 0.0f ? (x - lanes_.getX()) / lanes_.getWidth() : 0.0;
    return std::clamp(share, 0.0, 1.0) * beats_;
}

juce::Rectangle<float> LanePainter::lane(std::size_t lane) const
{
    const float top = lanes_.getY() + static_cast<float>(lane) * (lane_height_ + feel_roll::LANE_GAP);
    return {lanes_.getX(), top, lanes_.getWidth(), lane_height_};
}

std::optional<std::size_t> LanePainter::lane_at(float y) const
{
    for (std::size_t l = 0; l < count_; ++l)
        if (const auto band = lane(l); y >= band.getY() && y < band.getBottom())
            return l;
    return std::nullopt;
}

float LanePainter::y_of(std::size_t lane, const feel::LaneSpec& spec, double value) const
{
    const auto band = this->lane(lane).reduced(0.0f, spacing::XS);
    const double share = spec.high > spec.low ? (value - spec.low) / (spec.high - spec.low) : 0.0;
    return band.getBottom() - static_cast<float>(std::clamp(share, 0.0, 1.0)) * band.getHeight();
}

void LanePainter::paint_grid(juce::Graphics& g, std::span<const feel::LaneSpec> specs) const
{
    // the beats, a bar's whole line stronger, numbered on the ruler
    const double beat = parts::QUARTER_NOTE / signature_.denominator; // in quarter notes
    const auto beats = static_cast<int>(std::lround(beats_ / beat));
    g.setFont(Typefaces::get().body(typography::CAPTION));
    for (int b = 0; b <= beats; ++b)
    {
        const float x = x_of(b * beat);
        const bool bar = b % signature_.numerator == 0;
        g.setColour(juce::Colour(colours::LINE).withAlpha(bar ? 1.0f : feel_roll::BEAT_ALPHA));
        g.drawVerticalLine(static_cast<int>(std::round(x)), bar ? ruler_.getY() : ruler_.getCentreY(),
                           lanes_.getBottom());
        if (bar && b < beats)
        {
            g.setColour(juce::Colour(colours::TEXT_DIM));
            g.drawText(juce::String(b / signature_.numerator + 1),
                       juce::Rectangle<float>(x + spacing::XS, ruler_.getY(), static_cast<float>(feel_roll::NAMES),
                                              ruler_.getHeight() / 2.0f),
                       juce::Justification::centredLeft);
        }
    }
    // each lane's name, against its band
    g.setFont(Typefaces::get().body(typography::BODY));
    g.setColour(juce::Colour(colours::TEXT_DIM));
    for (std::size_t l = 0; l < count_ && l < specs.size(); ++l)
    {
        const auto band = lane(l);
        g.drawText(specs[l].name, band.withX(names_.getX()).withWidth(names_.getWidth()),
                   juce::Justification::centredLeft);
    }
}

void LanePainter::paint_lane(juce::Graphics& g, std::size_t lane, const feel::LaneSpec& spec,
                             const feel::FeelLanes& part, juce::Colour tint) const
{
    const auto band = this->lane(lane);
    g.setColour(juce::Colour(colours::RAISED));
    g.fillRect(band);
    if (lane >= part.knots.size() || part.knots[lane].empty())
        return;
    const std::vector<double>& knots = part.knots[lane];

    // the spans its recipes write, named
    g.setFont(Typefaces::get().body(typography::CAPTION));
    for (const feel::FeelZone& zone : part.zones)
    {
        if (zone.recipe.lane != lane)
            continue;
        const float from = x_of(static_cast<double>(zone.first) / feel::KNOTS_PER_BEAT);
        const float to = x_of(static_cast<double>(zone.end()) / feel::KNOTS_PER_BEAT);
        const juce::Rectangle<float> span(from, band.getY(), to - from, band.getHeight());
        g.setColour(tint.withAlpha(feel_roll::ZONE_FILL));
        g.fillRect(span);
        g.setColour(tint.withAlpha(feel_roll::ZONE_EDGE));
        g.drawVerticalLine(static_cast<int>(std::round(from)), span.getY(), span.getBottom());
        g.drawVerticalLine(static_cast<int>(std::round(to)), span.getY(), span.getBottom());
        g.setColour(juce::Colour(colours::TEXT_DIM));
        g.drawText(zone.recipe.shape, span.reduced(spacing::XS, 0.0f).removeFromTop(typography::CAPTION + spacing::XS),
                   juce::Justification::centredLeft, true);
    }

    // where it rests
    const float rest = y_of(lane, spec, spec.neutral);
    const float dashes[] = {feel_roll::NEUTRAL_DASH, feel_roll::NEUTRAL_DASH};
    g.setColour(juce::Colour(colours::TEXT_DIM).withAlpha(feel_roll::NEUTRAL_ALPHA));
    g.drawDashedLine(juce::Line<float>(band.getX(), rest, band.getRight(), rest), dashes, 2);

    // its curve, a sample a pixel, broken where a gated lane falls silent; its area from its zero
    const float zero = y_of(lane, spec, std::clamp(0.0, spec.low, spec.high));
    juce::Path curve, area;
    bool drawing = false;
    float last = band.getX();
    const auto close = [&] {
        if (!drawing)
            return;
        area.lineTo(last, zero);
        area.closeSubPath();
        drawing = false;
    };
    const auto width = static_cast<int>(std::ceil(band.getWidth()));
    for (int px = 0; px <= width; ++px)
    {
        const float x = band.getX() + static_cast<float>(std::min(px, width));
        const double knot = beat_at(x) * feel::KNOTS_PER_BEAT;
        const double value = feel::FeelCurve::at(knots, spec, std::min(knot, static_cast<double>(knots.size()) - 1e-9));
        if (spec.motion == feel::LaneMotion::gated && feel::FeelCurve::silent(spec, value))
        {
            close();
            continue;
        }
        const float y = y_of(lane, spec, value);
        if (!drawing)
        {
            curve.startNewSubPath(x, y);
            area.startNewSubPath(x, zero);
            drawing = true;
        }
        else
            curve.lineTo(x, y);
        area.lineTo(x, y);
        last = x;
    }
    close();
    g.setColour(tint.withAlpha(feel_roll::CURVE_FILL));
    g.fillPath(area);
    g.setColour(tint);
    g.strokePath(curve, juce::PathStrokeType(feel_roll::CURVE_WIDTH));
}

void LanePainter::paint_playhead(juce::Graphics& g, double beat) const
{
    const float x = x_of(beat);
    g.setColour(juce::Colour(colours::SIGNAL));
    g.drawLine(x, ruler_.getY(), x, lanes_.getBottom(), feel_roll::PLAYHEAD_WIDTH);
}
} // namespace grms::ui
