// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// An instrument as the room and its pictures draw it (app/widgets/room_view.hpp, app/widgets/place_view.hpp,
// app/widgets/instrument_picture.hpp), whatever its kind: the rings its level radiated lights, its shadow on the floor,
// its body, what lies under a point of the screen, where its label hangs. Each kind draws itself
// (app/room/hand_pan_figure.hpp, app/room/didgeridoo_figure.hpp); app/room/instrument_figures.hpp makes them.
#pragma once

#include <cstddef>
#include <cstdint>
#include <optional>

#include <juce_graphics/juce_graphics.h>

#include "app/room/room_camera.hpp"
#include "app/room/touch_marks.hpp"
#include "models/vector3.hpp"

namespace grms::ui
{
class InstrumentFigure
{
public:
    // the graph's voice `instrument`, its body and rings tinted `tint` (ARGB: its kind's, constants/ui/colours.hpp)
    InstrumentFigure(std::size_t instrument, std::uint32_t tint) : instrument_(instrument), tint_(tint) {}
    virtual ~InstrumentFigure() = default;
    InstrumentFigure(const InstrumentFigure&) = delete;
    InstrumentFigure& operator=(const InstrumentFigure&) = delete;

    // its rings drawn through `camera`, lit by `glow` (0 silent, 1 loud): under every instrument, so drawn before any
    // of them (Anthony, 16/12/2026)
    virtual void paint_rings(juce::Graphics& g, const RoomCamera& camera, float glow) const = 0;
    // its shadow on the floor (app/room/floor_shadow.hpp): under every instrument too
    virtual void paint_shadow(juce::Graphics& g, const RoomCamera& camera) const = 0;
    // the instrument drawn through `camera`, its body tinted by `glow`, the notes `marks` shows on it
    virtual void paint(juce::Graphics& g, const RoomCamera& camera, float glow, const TouchMarks& marks) const = 0;

    // the note drawn under `point`, if a click there plays one (a hand pan's field)
    virtual std::optional<int> note_under(juce::Point<float>, const RoomCamera&) const { return std::nullopt; }
    // whether `point` falls on the instrument or its rings (to pick it up)
    virtual bool under(juce::Point<float> point, const RoomCamera& camera) const = 0;
    // how high (m) the part of it drawn under `point` stands: a drag follows the pointer at that height, the part
    // grabbed staying under it (its middle's, for a body that stands at one height)
    virtual double grip_height(juce::Point<float>, const RoomCamera&) const { return middle().z; }

    // the top of the instrument in the room, where its label hangs
    virtual Vector3 top() const = 0;
    // its middle in the room: the farthest drawn first, a picture centred on it
    virtual Vector3 middle() const = 0;
    // its largest size (m): a picture frames it
    virtual double extent() const = 0;

    // the graph's voice it is
    std::size_t instrument() const { return instrument_; }

protected:
    // a level circle of the room as drawn, if it is all in front of the eyes (else empty)
    static juce::Path circle(const RoomCamera& camera, const Vector3& centre, double radius);
    // room_view::RINGS level rings round `centre`, outside `radius`, lit by `glow` in its tint
    void paint_rings_round(juce::Graphics& g, const RoomCamera& camera, const Vector3& centre, double radius,
                           float glow) const;
    // whether `point` falls within those rings
    static bool within_rings(juce::Point<float> point, const RoomCamera& camera, const Vector3& centre,
                             double radius);
    // the body's colour, the more of its tint the more `glow`
    juce::Colour body(float glow) const;
    // its tint, for its outlines
    juce::Colour tint() const { return juce::Colour(tint_); }

private:
    std::size_t instrument_;
    std::uint32_t tint_;
};
} // namespace grms::ui
