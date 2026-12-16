// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// The others drawn on the hand pan roll, under the part composed (Anthony, 16/12/2026: one space, the image of what
// the others play): each gap (a note the hand pan does not have, at its just place: app/roll/ghost_layout.hpp) a
// dashed ring on every line and its name in italics; each note with a pitch a faint ring in its instrument's
// colour (the part's own hits are discs), as big as it is loud, a trail up its column while its finger stays; each
// note without one a stroke across the whole roll at its time, as thick as it is loud. Nothing of it is edited.
#pragma once

#include <cstddef>
#include <string>
#include <vector>

#include <juce_gui_basics/juce_gui_basics.h>

#include "app/roll/roll_geometry.hpp"
#include "models/ghost_note.hpp"
#include "models/ui/step_range.hpp"

namespace grms::ui
{
class GhostPainter
{
public:
    // `ghosts` over a part of `steps` steps of `step_beats` quarter notes; `pitches` and `columns` the roll's (the hand
    // pan's notes, then its gaps), `own` of them the hand pan's
    GhostPainter(const std::vector<GhostNote>& ghosts, const std::vector<int>& pitches, const std::vector<int>& columns,
                 std::size_t own, double step_beats, int steps);

    // the gaps' dashed rings on the lines on screen
    void gaps(juce::Graphics& g, const RollGeometry& geometry, StepRange range) const;
    // the notes on screen, across a roll `width` wide
    void notes(juce::Graphics& g, const RollGeometry& geometry, StepRange range, float width) const;
    // the gaps' names, under their columns
    void gap_names(juce::Graphics& g, const RollGeometry& geometry, juce::Rectangle<float> area,
                   float roll_left) const;

    // an instrument's colour among the others
    static juce::Colour colour_of(std::size_t instrument);

private:
    const std::vector<GhostNote>& ghosts_;
    const std::vector<int>& pitches_;
    const std::vector<int>& columns_;
    std::size_t own_;
    double step_beats_;
    int steps_;
};
} // namespace grms::ui
