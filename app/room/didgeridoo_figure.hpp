// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// A didgeridoo as the room draws it (app/room/instrument_figure.hpp): its bore from the player's lips to its open end,
// each cross-section at its true diameter (the cylinder, then the flare: instruments/didgeridoo/bore_designer.hpp),
// drawn exactly as the union of its frustums (app/room/convex_hull.hpp); its open end seen into when it faces the
// eyes; the stand under its open end when it leans on one (instruments/didgeridoo/didgeridoo_layout.hpp); its shadow
// along its bore, blurred as high as each part of it stands.
#pragma once

#include <array>
#include <cstddef>
#include <vector>

#include "app/room/instrument_figure.hpp"
#include "models/didgeridoo/bore_design.hpp"
#include "models/pose.hpp"
#include "scene/geometry/frame.hpp"

namespace grms::ui
{
class DidgeridooFigure final : public InstrumentFigure
{
public:
    // a bore `design` held at `pose` (its frame at the lips: instruments/didgeridoo/didgeridoo_layout.hpp), on its
    // stand or not, the graph's voice `instrument`
    DidgeridooFigure(const didgeridoo::BoreDesign& design, const Pose& pose, bool supported, std::size_t instrument);

    void paint_rings(juce::Graphics& g, const RoomCamera& camera, float glow) const override;
    void paint_shadow(juce::Graphics& g, const RoomCamera& camera) const override;
    void paint(juce::Graphics& g, const RoomCamera& camera, float glow, const TouchMarks& marks) const override;
    bool under(juce::Point<float> point, const RoomCamera& camera) const override;
    // as high as its axis where it is drawn nearest `point` (the floor at its rings)
    double grip_height(juce::Point<float> point, const RoomCamera& camera) const override;

    // above the lips, over the middle of its bore
    Vector3 top() const override;
    Vector3 middle() const override;
    double extent() const override { return design_.length; }

    // its open end in the room, and the feet of its stand when it leans on one
    Vector3 open_end() const;
    std::vector<std::array<Vector3, 2>> legs() const;

private:
    // the cross-section `station` of room_view::BORE_STATIONS as drawn, all its points or none
    std::vector<juce::Point<float>> section(const RoomCamera& camera, int station) const;
    // the bore as drawn: each frustum the hull of its two cross-sections
    juce::Path bore(const RoomCamera& camera) const;
    // where station `station` stands along the bore (m from the lips)
    double along(int station) const;

    didgeridoo::BoreDesign design_;
    Pose pose_;
    Frame frame_;
    bool supported_;
};
} // namespace grms::ui
