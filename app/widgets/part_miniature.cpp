// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "app/widgets/part_miniature.hpp"

#include <algorithm>

#include "constants/ui/colours.hpp"
#include "constants/ui/conductor.hpp"

namespace grms::ui
{
void PartMiniature::paint(juce::Graphics& g, juce::Rectangle<float> area, const handpan::Pattern& pattern, int fields,
                          int steps)
{
    const int own = pattern.step_count();
    const int shown = steps > 0 ? steps : own;
    if (own <= 0 || shown <= 0 || fields <= 0)
        return;
    const float step_width = area.getWidth() / static_cast<float>(shown);
    const float row = area.getHeight() / static_cast<float>(fields);
    g.setColour(juce::Colour(colours::LINE));
    for (int bar = pattern.steps_per_bar(); bar < shown; bar += pattern.steps_per_bar())
        g.drawVerticalLine(static_cast<int>(area.getX() + static_cast<float>(bar) * step_width), area.getY(), area.getBottom());
    for (int copy = 0; copy < shown; copy += own)
        for (const handpan::PatternHit& hit : pattern.hits)
        {
            const int step = copy + hit.step;
            if (step >= shown || hit.field < 0 || hit.field >= fields)
                continue;
            const float radius = conductor::HIT_DOT_MIN +
                                 static_cast<float>(std::clamp(hit.size, 0.0, 1.0)) *
                                     (conductor::HIT_DOT_MAX - conductor::HIT_DOT_MIN);
            const float x = area.getX() + (static_cast<float>(step) + 0.5f) * step_width;
            const float y = area.getBottom() - (static_cast<float>(hit.field) + 0.5f) * row;
            const bool harmonic = hit.kind == handpan::HitKind::harmonic_fifth ||
                                  hit.kind == handpan::HitKind::harmonic_octave;
            juce::Colour colour(harmonic ? colours::ACCENT : colours::TEXT);
            if (hit.kind == handpan::HitKind::muted)
                colour = juce::Colour(colours::TEXT_DIM);
            g.setColour(colour);
            g.fillEllipse(x - radius, y - radius, 2.0f * radius, 2.0f * radius);
        }
}
} // namespace grms::ui
