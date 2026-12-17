// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "app/room/didgeridoo_figure.hpp"

#include <cmath>
#include <limits>
#include <numbers>

#include "app/room/convex_hull.hpp"
#include "app/room/floor_shadow.hpp"
#include "constants/ui/colours.hpp"
#include "constants/ui/room_view.hpp"
#include "constants/ui/sizes.hpp"
#include "instruments/didgeridoo/bore_designer.hpp"
#include "kit/vector_math.hpp"

namespace grms::ui
{
DidgeridooFigure::DidgeridooFigure(const didgeridoo::BoreDesign& design, const Pose& pose, bool supported,
                                   std::size_t instrument)
    : InstrumentFigure(instrument, colours::DIDGERIDOO), design_(design), pose_(pose), frame_(pose),
      supported_(supported)
{
}

double DidgeridooFigure::along(int station) const
{
    return design_.length * station / (room_view::BORE_STATIONS - 1);
}

Vector3 DidgeridooFigure::open_end() const { return frame_.to_room(Vector3{design_.length, 0.0, 0.0}); }

Vector3 DidgeridooFigure::middle() const { return frame_.to_room(Vector3{design_.length / 2.0, 0.0, 0.0}); }

Vector3 DidgeridooFigure::top() const
{
    const Vector3 over = middle();
    return {over.x, over.y, pose_.position.z + design_.mouth_diameter / 2.0};
}

std::vector<std::array<Vector3, 2>> DidgeridooFigure::legs() const
{
    if (!supported_)
        return {};
    const Vector3 held = frame_.to_room(Vector3{design_.length - room_view::SUPPORT_FROM_END, 0.0, 0.0});
    // the feet each side of the bore, square to it on the floor
    const Vector3 bore = VectorMath::subtract(open_end(), pose_.position);
    const double level = std::hypot(bore.x, bore.y);
    const Vector3 side = level > 0.0 ? Vector3{-bore.y / level, bore.x / level, 0.0} : Vector3{0.0, 1.0, 0.0};
    std::vector<std::array<Vector3, 2>> both;
    for (const double s : {-1.0, 1.0})
        both.push_back({held, {held.x + s * room_view::SUPPORT_SPREAD * side.x,
                               held.y + s * room_view::SUPPORT_SPREAD * side.y, 0.0}});
    return both;
}

std::vector<juce::Point<float>> DidgeridooFigure::section(const RoomCamera& camera, int station) const
{
    const double x = along(station);
    const double r = didgeridoo::BoreDesigner::diameter_at(design_, x) / 2.0;
    std::vector<juce::Point<float>> drawn;
    for (int k = 0; k < room_view::CIRCLE_POINTS; ++k)
    {
        const double a = 2.0 * std::numbers::pi * k / room_view::CIRCLE_POINTS;
        const auto p = camera.project(frame_.to_room(Vector3{x, r * std::cos(a), r * std::sin(a)}));
        if (!p)
            return {};
        drawn.push_back(*p);
    }
    return drawn;
}

juce::Path DidgeridooFigure::bore(const RoomCamera& camera) const
{
    juce::Path joined;
    std::vector<juce::Point<float>> before = section(camera, 0);
    for (int s = 1; s < room_view::BORE_STATIONS; ++s)
    {
        std::vector<juce::Point<float>> next = section(camera, s);
        if (!before.empty() && !next.empty())
        {
            std::vector<juce::Point<float>> both = before;
            both.insert(both.end(), next.begin(), next.end());
            joined.addPath(ConvexHull::of(std::move(both)));
        }
        before = std::move(next);
    }
    joined.setUsingNonZeroWinding(true);
    return joined;
}

void DidgeridooFigure::paint_rings(juce::Graphics& g, const RoomCamera& camera, float glow) const
{
    // round its open end, where it sounds from, on the floor under it
    const Vector3 end = open_end();
    paint_rings_round(g, camera, {end.x, end.y, 0.0}, design_.end_diameter / 2.0, glow);
}

void DidgeridooFigure::paint_shadow(juce::Graphics& g, const RoomCamera& camera) const
{
    std::vector<Vector3> axis;
    std::vector<double> radii;
    for (int s = 0; s < room_view::BORE_STATIONS; ++s)
    {
        axis.push_back(frame_.to_room(Vector3{along(s), 0.0, 0.0}));
        radii.push_back(didgeridoo::BoreDesigner::diameter_at(design_, along(s)) / 2.0);
    }
    FloorShadow::paint(g, camera, axis, radii);
}

void DidgeridooFigure::paint(juce::Graphics& g, const RoomCamera& camera, float glow, const TouchMarks&) const
{
    // its stand first: the bore lies on it
    g.setColour(juce::Colour(colours::LINE));
    for (const auto& [from, to] : legs())
        if (const auto leg = camera.project(from, to))
            g.drawLine(*leg, static_cast<float>(room_view::SUPPORT_LEG) * camera.scale_at(from));
    // its outline in its tint: the frustums stroked twice as wide, then filled over, leaving only the outer half
    const juce::Path drawn = bore(camera);
    g.setColour(tint());
    g.strokePath(drawn, juce::PathStrokeType(2.0f * borders::RING));
    g.setColour(body(glow));
    g.fillPath(drawn);
    // each end seen into when it faces the eyes: dark inside its rim
    const auto end = [&](int station, double outward) {
        const Vector3 centre = frame_.to_room(Vector3{along(station), 0.0, 0.0});
        const Vector3 axis = VectorMath::subtract(frame_.to_room(Vector3{along(station) + outward, 0.0, 0.0}), centre);
        if (VectorMath::dot(axis, VectorMath::subtract(camera.eyes(), centre)) <= 0.0)
            return;
        const std::vector<juce::Point<float>> rim = section(camera, station);
        if (rim.empty())
            return;
        juce::Path opening;
        opening.startNewSubPath(rim.front());
        for (std::size_t k = 1; k < rim.size(); ++k)
            opening.lineTo(rim[k]);
        opening.closeSubPath();
        g.setColour(juce::Colour(colours::SHADOW));
        g.fillPath(opening);
        g.setColour(tint());
        g.strokePath(opening, juce::PathStrokeType(borders::RING));
    };
    end(room_view::BORE_STATIONS - 1, 1.0);
    end(0, -1.0);
}

double DidgeridooFigure::grip_height(juce::Point<float> point, const RoomCamera& camera) const
{
    if (!bore(camera).contains(point))
        return 0.0; // on its rings, on the floor
    // the stretch of its axis drawn nearest the point, and how far along it
    double height = pose_.position.z;
    float nearest = std::numeric_limits<float>::max();
    for (int s = 0; s + 1 < room_view::BORE_STATIONS; ++s)
    {
        const Vector3 from = frame_.to_room(Vector3{along(s), 0.0, 0.0});
        const Vector3 to = frame_.to_room(Vector3{along(s + 1), 0.0, 0.0});
        const auto drawn = camera.project(from, to);
        if (!drawn)
            continue;
        juce::Point<float> on;
        const float distance = drawn->getDistanceFromPoint(point, on);
        if (distance >= nearest)
            continue;
        nearest = distance;
        const float length = drawn->getLength();
        const double t = length > 0.0f ? drawn->getStart().getDistanceFrom(on) / length : 0.0;
        height = from.z + t * (to.z - from.z);
    }
    return height;
}

bool DidgeridooFigure::under(juce::Point<float> point, const RoomCamera& camera) const
{
    const Vector3 end = open_end();
    return within_rings(point, camera, {end.x, end.y, 0.0}, design_.end_diameter / 2.0) ||
           bore(camera).contains(point);
}
} // namespace grms::ui
