// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "app/roll/roll_painter.hpp"

#include <algorithm>
#include <cstddef>

#include "app/style/typefaces.hpp"
#include "constants/ui/colours.hpp"
#include "constants/ui/roll.hpp"
#include "constants/ui/sizes.hpp"
#include "constants/ui/typography.hpp"
#include "instruments/handpan/field_shapes.hpp"

namespace grms::ui
{
namespace
{
juce::Rectangle<float> circle(RollPoint centre, double radius)
{
    const auto d = static_cast<float>(2.0 * radius);
    return juce::Rectangle<float>(d, d).withCentre({static_cast<float>(centre.x), static_cast<float>(centre.y)});
}

juce::Colour hand_colour(Hand hand) { return juce::Colour(hand == Hand::right ? colours::RIGHT_HAND : colours::LEFT_HAND); }
} // namespace

RollPainter::RollPainter(const handpan::Pattern& pattern, const std::vector<int>& columns,
                         const std::vector<std::optional<Hand>>& hands, const std::vector<float>& glow,
                         const RollEdits& edits, int playing_step)
    : pattern_(pattern), columns_(columns), hands_(hands), glow_(glow), edits_(edits), playing_(playing_step)
{
}

float RollPainter::rhythm_mark(const handpan::Pattern& pattern, int step)
{
    const int per_beat = std::max(1, pattern.steps_per_beat);
    const int in_beat = step % per_beat;
    if (step % std::max(1, pattern.steps_per_bar()) == 0)
        return roll::MARK_DOWNBEAT;
    if (in_beat == 0)
        return roll::MARK_BEAT;
    if (per_beat % 2 == 0 && in_beat == per_beat / 2)
        return roll::MARK_OFF_BEAT;
    return roll::MARK_OTHER;
}

// a selected bar: a wash of the accent over its lines (the arcs' lifted middles included)
void RollPainter::selected_bars(juce::Graphics& g, const RollGeometry& geometry, float width) const
{
    const int per_bar = pattern_.steps_per_bar();
    g.setColour(juce::Colour(colours::ACCENT).withAlpha(opacity::HOVER));
    for (const int bar : edits_.selected_bars())
    {
        const double first = static_cast<double>(bar) * per_bar, last = first + per_bar - 1;
        const double top = geometry.row_y(last + 0.5) - roll::ARC_LIFT * geometry.row_height();
        const double bottom = geometry.row_y(first - 0.5);
        g.fillRect(juce::Rectangle<double>(0.0, top, width, bottom - top).toFloat());
    }
}

void RollPainter::fields(juce::Graphics& g, const RollGeometry& geometry, StepRange range) const
{
    for (int s = range.first; s <= range.last; ++s)
    {
        const bool playing = s == playing_;
        const float mark = rhythm_mark(pattern_, s);
        const juce::Colour ring = playing ? juce::Colour(colours::SIGNAL)
                                          : juce::Colour(colours::LINE).interpolatedWith(juce::Colour(colours::TEXT_DIM), mark);
        const float width = playing || mark >= roll::MARK_BEAT ? borders::RING : borders::HAIRLINE;
        for (const int column : columns_)
        {
            const juce::Rectangle<float> area = circle(geometry.centre(s, column), geometry.radius(column));
            g.setColour(juce::Colour(colours::RAISED));
            g.fillEllipse(area);
            g.setColour(ring);
            g.drawEllipse(area, width);
            sweet_spots(g, geometry.centre(s, column), geometry.radius(column));
        }
    }
}

// a field's sweet spots, faint, left out on circles too small to hold them
void RollPainter::sweet_spots(juce::Graphics& g, RollPoint centre, double radius) const
{
    if (radius < roll::ZONE_MIN_RADIUS)
        return;
    const auto cx = static_cast<float>(centre.x), cy = static_cast<float>(centre.y), r = static_cast<float>(radius);
    const float half = 0.5f * static_cast<float>(roll::ZONE_MARK) * r;
    const auto o = static_cast<float>(handpan::FieldShapes::octave_antinode().x) * r;
    const auto p = static_cast<float>(handpan::FieldShapes::fifth_antinode().y) * r;
    g.setColour(juce::Colour(colours::TEXT_DIM).withAlpha(roll::ZONE_OPACITY));
    g.fillEllipse(juce::Rectangle<float>(2.0f * borders::RING, 2.0f * borders::RING).withCentre({cx, cy}));
    for (const float side : {-1.0f, 1.0f})
    {
        g.drawLine(cx + side * o - half, cy, cx + side * o + half, cy, borders::RING);
        g.drawLine(cx, cy + side * p - half, cx, cy + side * p + half, borders::RING);
    }
}

void RollPainter::hits(juce::Graphics& g, const RollGeometry& geometry, StepRange range) const
{
    const std::vector<handpan::PatternHit>& hits = pattern_.hits;
    for (std::size_t i = 0; i < hits.size(); ++i)
    {
        const handpan::PatternHit& hit = hits[i];
        if (hit.step < range.first || hit.step > range.last || hit.field < 0 ||
            hit.field >= static_cast<int>(columns_.size()))
            continue;
        const int column = columns_[static_cast<std::size_t>(hit.field)];
        const RollPoint centre = geometry.hit_centre(hit.step, column, hit.x, hit.y, hit.size);
        const double radius = geometry.hit_radius(column, hit.size);
        const juce::Rectangle<float> area = circle(centre, radius);
        const bool selected = edits_.selected(static_cast<int>(i));
        const std::optional<Hand> hand = i < hands_.size() ? hands_[i] : std::nullopt;
        if (!hand) // refused: hollow, ringed and crossed
        {
            g.setColour(juce::Colour(colours::REFUSED));
            g.drawEllipse(area, borders::RING);
            const juce::Rectangle<float> cross = area.reduced(area.getWidth() * roll::MUTE_INSET);
            g.drawLine(cross.getX(), cross.getY(), cross.getRight(), cross.getBottom(), borders::RING);
            g.drawLine(cross.getX(), cross.getBottom(), cross.getRight(), cross.getY(), borders::RING);
            if (selected)
            {
                g.setColour(juce::Colour(colours::TEXT));
                g.drawEllipse(area.expanded(borders::RING), borders::HAIRLINE);
            }
            continue;
        }
        const juce::Colour colour = hand_colour(*hand);
        const float light = i < glow_.size() ? glow_[i] : 0.0f;
        if (light > 0.0f) // a halo of the hand's colour, fading with the note
        {
            const juce::Rectangle<float> halo =
                circle(centre, radius * (1.0 + roll::GLOW_SPREAD * light) + geometry.radius(column) * light);
            g.setGradientFill(juce::ColourGradient(colour.withAlpha(roll::GLOW_STRENGTH * light), halo.getCentre(),
                                                   colour.withAlpha(0.0f), {halo.getCentreX(), halo.getY()}, true));
            g.fillEllipse(halo);
        }
        g.setColour(colour.brighter(0.5f * light));
        g.fillEllipse(area);
        g.setColour(juce::Colour(colours::WINDOW));
        if (hit.kind == handpan::HitKind::muted) // the finger stays: a bar across, as a damper
            g.drawLine(area.getX() + roll::MUTE_INSET * area.getWidth(), area.getCentreY(),
                       area.getRight() - roll::MUTE_INSET * area.getWidth(), area.getCentreY(), borders::RING);
        else if (hit.kind != handpan::HitKind::strike) // a harmonic: the interval it brings out
        {
            g.setFont(Typefaces::get().strong(area.getHeight() * roll::HARMONIC_LABEL_SHARE));
            g.drawText(hit.kind == handpan::HitKind::harmonic_fifth ? "5" : "8", area, juce::Justification::centred,
                       false);
        }
        g.setColour(juce::Colour(selected ? colours::TEXT : colours::WINDOW));
        g.drawEllipse(area, selected ? borders::RING : borders::HAIRLINE);
    }
}

void RollPainter::gutters(juce::Graphics& g, const RollGeometry& geometry, StepRange range, juce::Rectangle<float> left,
                          juce::Rectangle<float> right, float roll_top) const
{
    const int per_bar = pattern_.steps_per_bar(), per_beat = std::max(1, pattern_.steps_per_beat);
    const std::vector<int>& bars = edits_.selected_bars();
    for (int s = range.first; s <= range.last; ++s)
    {
        const float y = roll_top + static_cast<float>(geometry.row_y(s));
        const bool bar_start = s % per_bar == 0, beat_start = s % per_beat == 0;
        if (beat_start)
        {
            const juce::Rectangle<float> label =
                left.withHeight(bar_start ? roll::BAR_LABEL_HEIGHT : roll::BEAT_LABEL_HEIGHT)
                    .withCentre({left.getCentreX(), y});
            if (bar_start)
            {
                const int bar = s / per_bar;
                const bool selected = std::find(bars.begin(), bars.end(), bar) != bars.end();
                const juce::Rectangle<float> badge = label.withSizeKeepingCentre(
                    std::min(label.getWidth() - 2.0f * borders::CORNER, static_cast<float>(roll::BAR_BADGE)),
                    roll::BADGE_HEIGHT);
                const juce::Colour accent(colours::ACCENT);
                g.setColour(selected ? accent : accent.withAlpha(roll::BADGE_FILL));
                g.fillRoundedRectangle(badge, borders::CORNER);
                g.setColour(accent.withAlpha(roll::BADGE_RING));
                g.drawRoundedRectangle(badge, borders::CORNER, borders::HAIRLINE);
                g.setColour(juce::Colour(selected ? colours::WINDOW : colours::TEXT));
                g.setFont(Typefaces::get().strong(typography::SMALL));
                g.drawText(juce::String(bar + 1), label, juce::Justification::centred, false);
            }
            else
            {
                g.setColour(juce::Colour(colours::TEXT_DIM));
                g.setFont(Typefaces::get().body(typography::CAPTION));
                g.drawText(juce::String((s % per_bar) / per_beat + 1), label, juce::Justification::centred, false);
            }
        }
        const bool playing = s == playing_;
        const float led = playing ? roll::LED_PLAYING : (beat_start ? roll::LED_BEAT : roll::LED_STEP);
        g.setColour(juce::Colour(playing ? colours::SIGNAL : (beat_start ? colours::TEXT_DIM : colours::LINE)));
        g.fillEllipse(juce::Rectangle<float>(led, led).withCentre({right.getCentreX(), y}));
    }
}

// the fields' names, under the lowest line's circles
void RollPainter::names(juce::Graphics& g, const RollGeometry& geometry, juce::Rectangle<float> area, float roll_left,
                        const std::vector<std::string>& names) const
{
    g.setColour(juce::Colour(colours::TEXT_DIM));
    g.setFont(Typefaces::get().body(typography::SMALL));
    for (std::size_t f = 0; f < names.size() && f < columns_.size(); ++f)
    {
        const float x = roll_left + static_cast<float>(geometry.centre(0, columns_[f]).x);
        const juce::Rectangle<float> label =
            area.withWidth(static_cast<float>(geometry.column_spacing())).withCentre({x, area.getCentreY()});
        g.drawText(juce::String::fromUTF8(names[f].c_str()), label, juce::Justification::centred, false);
    }
}
} // namespace grms::ui
