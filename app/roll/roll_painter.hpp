// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// The hand pan roll drawn (GRM Hand Pan v0.2.3's SequencerView): on each step's line the fields in an arc, their sweet
// spots faint ('D' a dot, 'O' a dash on each side along the long axis, 'P' above and below across it); the lines of a
// bar's first beat, of the beats and of the off-beats stand out, to read the rhythm; on them the hits, in the colour
// of the hand the player strikes them with (instruments/handpan/part_rehearsal.hpp), as big
// as they are loud; a muted hit barred (the finger stays), a harmonic marked 5 (the fifth) or 8 (the octave); a hit no
// hand can play hollow, ringed and crossed in the refused colour: the instrument says no. A hit glows when it plays,
// then fades. On the left the bars' numbers and the beats, on the right a light a step (the step playing lit), under
// the arcs the fields' names.
#pragma once

#include <optional>
#include <string>
#include <vector>

#include <juce_gui_basics/juce_gui_basics.h>

#include "app/roll/roll_edits.hpp"
#include "app/roll/roll_geometry.hpp"
#include "models/hand.hpp"
#include "models/handpan/pattern.hpp"
#include "models/ui/step_range.hpp"

namespace grms::ui
{
class RollPainter
{
public:
    // what is drawn: the pattern, each field's column, the hand of each hit (none: refused), each hit's light, the
    // selection, the step playing (-1: none)
    RollPainter(const handpan::Pattern& pattern, const std::vector<int>& columns,
                const std::vector<std::optional<Hand>>& hands, const std::vector<float>& glow, const RollEdits& edits,
                int playing_step);

    // in the roll's area (its origin at the area's top left)
    void selected_bars(juce::Graphics& g, const RollGeometry& geometry, float width) const;
    void fields(juce::Graphics& g, const RollGeometry& geometry, StepRange range) const;
    void hits(juce::Graphics& g, const RollGeometry& geometry, StepRange range) const;

    // in the view: the gutters beside the roll's area, the names under it (`roll_top` the area's top, `roll_left` its
    // left edge)
    void gutters(juce::Graphics& g, const RollGeometry& geometry, StepRange range, juce::Rectangle<float> left,
                 juce::Rectangle<float> right, float roll_top) const;
    void names(juce::Graphics& g, const RollGeometry& geometry, juce::Rectangle<float> area, float roll_left,
               const std::vector<std::string>& names) const;

    // how a line stands out: a bar's first beat, a beat, an off-beat, another step (0..1)
    static float rhythm_mark(const handpan::Pattern& pattern, int step);

private:
    void sweet_spots(juce::Graphics& g, RollPoint centre, double radius) const;

    const handpan::Pattern& pattern_;
    const std::vector<int>& columns_;
    const std::vector<std::optional<Hand>>& hands_;
    const std::vector<float>& glow_;
    const RollEdits& edits_;
    int playing_;
};
} // namespace grms::ui
