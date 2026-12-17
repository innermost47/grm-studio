// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// A part's Feel lanes drawn (modules/feel), whatever the instrument (Anthony, 17/12/2026: the lanes stacked on one time
// axis): the bars and beats on top, each lane's name on the left, then each lane in its band, the whole part across:
// the spans its recipes write, named; the line where it rests; its curve as the player follows it
// (modules/feel/feel_curve.hpp: smooth, held, or silent where a gated lane falls to its lowest), its area filled from
// its zero; the playhead across them all. Where a beat or a lane lies, for the roll's gestures.
#pragma once

#include <cstddef>
#include <optional>
#include <span>

#include <juce_graphics/juce_graphics.h>

#include "models/feel/feel_lanes.hpp"
#include "models/feel/lane_spec.hpp"
#include "models/time_signature.hpp"

namespace grms::ui
{
class LanePainter
{
public:
    // `lanes` lanes of a part `beats` quarter notes long in `signature`, drawn in `area`
    LanePainter(juce::Rectangle<float> area, std::size_t lanes, double beats, TimeSignature signature);

    // where beat `beat` (quarter notes from the part's start) is drawn, and the beat drawn at `x` (within the part)
    float x_of(double beat) const;
    double beat_at(float x) const;
    // lane `lane`'s band, and the lane under `y` (none: the ruler or a gap)
    juce::Rectangle<float> lane(std::size_t lane) const;
    std::optional<std::size_t> lane_at(float y) const;
    // where the lanes' curves run, and the ruler above them
    juce::Rectangle<float> lanes() const { return lanes_; }
    juce::Rectangle<float> ruler() const { return ruler_; }

    // the ruler (bars numbered, beats ticked), each lane's name, the beats' lines down the lanes
    void paint_grid(juce::Graphics& g, std::span<const feel::LaneSpec> specs) const;
    // lane `lane` of `part` (`spec` says its values), its curve and the spans of its recipes in `tint`
    void paint_lane(juce::Graphics& g, std::size_t lane, const feel::LaneSpec& spec, const feel::FeelLanes& part,
                    juce::Colour tint) const;
    // the stretch chosen, from beat `from` to beat `to`, on the ruler and across the lanes
    void paint_chosen(juce::Graphics& g, double from, double to) const;
    // the playhead at beat `beat` of the part
    void paint_playhead(juce::Graphics& g, double beat) const;

private:
    // where value `value` of `spec` lies in lane `lane`'s band
    float y_of(std::size_t lane, const feel::LaneSpec& spec, double value) const;

    juce::Rectangle<float> ruler_, names_, lanes_;
    std::size_t count_;
    double beats_;
    TimeSignature signature_;
    float lane_height_;
};
} // namespace grms::ui
