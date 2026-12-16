// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "app/roll/ghost_painter.hpp"

#include <algorithm>
#include <cmath>
#include <optional>

#include "app/roll/ghost_layout.hpp"
#include "app/style/typefaces.hpp"
#include "constants/ui/colours.hpp"
#include "constants/ui/roll.hpp"
#include "constants/ui/sizes.hpp"
#include "constants/ui/typography.hpp"
#include "kit/note_names.hpp"

namespace grms::ui
{
namespace
{
juce::Rectangle<float> circle(RollPoint centre, double radius)
{
    const auto r = static_cast<float>(radius);
    return {static_cast<float>(centre.x) - r, static_cast<float>(centre.y) - r, 2.0f * r, 2.0f * r};
}
} // namespace

GhostPainter::GhostPainter(const std::vector<GhostNote>& ghosts, const std::vector<int>& pitches,
                           const std::vector<int>& columns, std::size_t own, double step_beats, int steps)
    : ghosts_(ghosts), pitches_(pitches), columns_(columns), own_(own), step_beats_(step_beats), steps_(steps)
{
}

juce::Colour GhostPainter::colour_of(std::size_t instrument)
{
    return juce::Colour(colours::GHOSTS[instrument % colours::GHOSTS.size()]);
}

void GhostPainter::gaps(juce::Graphics& g, const RollGeometry& geometry, StepRange range) const
{
    g.setColour(juce::Colour(colours::TEXT_DIM).withAlpha(roll::GHOST_GAP));
    const float dashes[] = {roll::GHOST_DASH, roll::GHOST_DASH};
    for (int s = range.first; s <= range.last; ++s)
        for (std::size_t k = own_; k < columns_.size(); ++k)
        {
            juce::Path ring, dashed;
            ring.addEllipse(circle(geometry.centre(s, columns_[k]), geometry.radius(columns_[k])));
            juce::PathStrokeType(borders::HAIRLINE).createDashedStroke(dashed, ring, dashes, 2);
            g.fillPath(dashed);
        }
}

void GhostPainter::notes(juce::Graphics& g, const RollGeometry& geometry, StepRange range, float width) const
{
    for (const GhostNote& ghost : ghosts_)
    {
        const double step = GhostLayout::step_of(ghost.beat, step_beats_, steps_);
        if (step < range.first - 0.5 || step > range.last + 0.5)
            continue;
        const juce::Colour colour = colour_of(ghost.instrument);
        if (const std::optional<int> column = GhostLayout::column_of(ghost, pitches_, columns_))
        {
            const RollPoint at = geometry.centre(step, *column);
            if (ghost.length > 0.0)
            {
                const RollPoint until = geometry.centre(step + ghost.length / step_beats_, *column);
                g.setColour(colour.withAlpha(roll::GHOST_FILL));
                g.drawLine(static_cast<float>(at.x), static_cast<float>(at.y), static_cast<float>(until.x),
                           static_cast<float>(until.y), borders::RING);
            }
            // a ring, never filled: the part's own hits are discs
            g.setColour(colour.withAlpha(roll::GHOST_LINE));
            g.drawEllipse(circle(at, geometry.hit_radius(*column, ghost.strength)), borders::RING);
            continue;
        }
        // no pitch: a stroke across the roll, along the arc of its line
        // (the columns the geometry lays, from one edge of the roll to the other)
        juce::Path stroke;
        const auto reach = geometry.column_spacing() > 0.0
                               ? static_cast<int>(std::floor(width / geometry.column_spacing() / 2.0))
                               : 0;
        stroke.startNewSubPath(0.0f, static_cast<float>(geometry.centre(step, -reach).y));
        for (int c = -reach; c <= reach; ++c)
        {
            const RollPoint p = geometry.centre(step, c);
            stroke.lineTo(static_cast<float>(p.x), static_cast<float>(p.y));
        }
        stroke.lineTo(width, static_cast<float>(geometry.centre(step, reach).y));
        g.setColour(colour.withAlpha(roll::GHOST_LINE));
        g.strokePath(stroke, juce::PathStrokeType(roll::GHOST_STROKE_MIN + static_cast<float>(ghost.strength) *
                                                                               (roll::GHOST_STROKE_MAX -
                                                                                roll::GHOST_STROKE_MIN),
                                                  juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    }
}

void GhostPainter::gap_names(juce::Graphics& g, const RollGeometry& geometry, juce::Rectangle<float> area,
                             float roll_left) const
{
    g.setColour(juce::Colour(colours::TEXT_DIM));
    g.setFont(Typefaces::get().italic(typography::SMALL));
    for (std::size_t k = own_; k < columns_.size() && k < pitches_.size(); ++k)
    {
        const float x = roll_left + static_cast<float>(geometry.centre(0, columns_[k]).x);
        const juce::Rectangle<float> label =
            area.withWidth(static_cast<float>(geometry.column_spacing())).withCentre({x, area.getCentreY()});
        g.drawText(juce::String::fromUTF8(notes::name_of_midi(pitches_[k]).c_str()), label,
                   juce::Justification::centred, false);
    }
}
} // namespace grms::ui
