// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "app/room/stand_guides.hpp"

#include <algorithm>
#include <cmath>
#include <cstdint>

#include "app/style/typefaces.hpp"
#include "constants/angles.hpp"
#include "constants/ui/colours.hpp"
#include "constants/ui/room_view.hpp"
#include "constants/ui/sizes.hpp"
#include "constants/ui/typography.hpp"

namespace grms::ui
{
namespace
{
const char* const DEGREE = "\xc2\xb0";
const char* const BETWEEN = "  \xc2\xb7  ";

juce::String metres(double value) { return juce::String(value, 2) + " m"; }

// a value with its sign, as a change is told
juce::String signed_text(double value, int decimals)
{
    return (value > 0.0 ? "+" : "") + juce::String(value, decimals);
}

juce::Colour axis(std::uint32_t colour) { return juce::Colour(colour).withAlpha(room_view::GUIDE_AXIS_ALPHA); }

void stroke(juce::Graphics& g, const juce::Path& path, bool dashed)
{
    const juce::PathStrokeType type(borders::RING);
    if (!dashed)
    {
        g.strokePath(path, type);
        return;
    }
    const float dash[] = {room_view::GUIDE_DASH, room_view::GUIDE_DASH};
    juce::Path dashes;
    type.createDashedStroke(dashes, path, dash, 2);
    g.fillPath(dashes);
}

// the room points joined as drawn, each piece behind the eyes left out
juce::Path joined(const RoomCamera& camera, const std::vector<Vector3>& points)
{
    juce::Path path;
    for (std::size_t k = 1; k < points.size(); ++k)
        if (const auto piece = camera.project(points[k - 1], points[k]))
        {
            if (path.isEmpty() || path.getCurrentPosition() != piece->getStart())
                path.startNewSubPath(piece->getStart());
            path.lineTo(piece->getEnd());
        }
    return path;
}

Vector3 at_level(const Vector3& point, double level) { return {point.x, point.y, level}; }

// the yaw (degrees) from `from` toward `to`, seen from above
double bearing(const Vector3& from, const Vector3& to)
{
    return std::atan2(to.y - from.y, to.x - from.x) * angles::DEGREES_PER_RADIAN;
}

// the point `radius` from `centre` toward `yaw`, level with it
Vector3 round(const Vector3& centre, double radius, double yaw)
{
    const double a = yaw * angles::RADIANS_PER_DEGREE;
    return {centre.x + radius * std::cos(a), centre.y + radius * std::sin(a), centre.z};
}
} // namespace

juce::Colour StandGuides::colour(bool start)
{
    return start ? juce::Colour(colours::TEXT_DIM).withAlpha(room_view::GUIDE_START_ALPHA)
                 : juce::Colour(colours::ACCENT);
}

void StandGuides::label(juce::Graphics& g, juce::Point<float> at, const juce::String& text, juce::Colour colour,
                        bool left)
{
    // on a pill of the panel's colour, as the instruments' names, to be read over whatever lies behind
    const juce::Font font = Typefaces::get().body(typography::CAPTION);
    const float width = juce::GlyphArrangement::getStringWidth(font, text) + 2.0f * spacing::MD;
    const float from = left ? at.x - spacing::SM - width : at.x + spacing::SM;
    const juce::Rectangle<float> pill(from, at.y - typography::CAPTION / 2.0f - spacing::XS, width,
                                      typography::CAPTION + 2.0f * spacing::XS);
    g.setColour(juce::Colour(colours::PANEL));
    g.fillRoundedRectangle(pill, pill.getHeight() / 2.0f);
    g.setFont(font);
    g.setColour(colour);
    g.drawText(text, pill, juce::Justification::centred, false);
}

void StandGuides::footprint(juce::Graphics& g, const RoomCamera& camera, const Vector3& centre, double radius,
                            bool start)
{
    g.setColour(colour(start));
    stroke(g, level_arc(camera, centre, radius, 0.0, 360.0), start);
}

void StandGuides::plumb(juce::Graphics& g, const RoomCamera& camera, const Vector3& at)
{
    g.setColour(colour(true));
    stroke(g, joined(camera, {at, at_level(at, 0.0)}), true);
}

juce::Path StandGuides::level_arc(const RoomCamera& camera, const Vector3& centre, double radius, double from_yaw,
                                  double turn)
{
    std::vector<Vector3> points;
    const int count = std::max(2, static_cast<int>(std::ceil(std::abs(turn) / 360.0 * room_view::GUIDE_ARC_POINTS)));
    for (int k = 0; k <= count; ++k)
        points.push_back(round(centre, radius, from_yaw + turn * k / count));
    return joined(camera, points);
}

void StandGuides::paint_move(juce::Graphics& g, const RoomCamera& camera, const Pose& from, const Pose& to,
                             double radius, const Vector3& room, Layer layer)
{
    const Vector3& end = to.position;
    const Vector3 start = at_level(from.position, end.z);
    if (layer == Layer::text)
    {
        const double dx = end.x - start.x, dy = end.y - start.y;
        const juce::String moved = "x " + signed_text(dx, 2) + "  y " + signed_text(dy, 2) +
                                   juce::String::fromUTF8(BETWEEN) + metres(std::hypot(dx, dy));
        if (const auto at = camera.project(round(end, radius, bearing(start, end))))
            label(g, *at, moved, colour(false), false);
        return;
    }
    // the room's axes through it, wall to wall
    g.setColour(axis(colours::AXIS_X));
    stroke(g, joined(camera, {{0.0, end.y, end.z}, {room.x, end.y, end.z}}), false);
    g.setColour(axis(colours::AXIS_Y));
    stroke(g, joined(camera, {{end.x, 0.0, end.z}, {end.x, room.y, end.z}}), false);
    footprint(g, camera, start, radius, true);
    g.setColour(colour(true));
    stroke(g, joined(camera, {start, end}), true);
    plumb(g, camera, end);
}

void StandGuides::paint_turn(juce::Graphics& g, const RoomCamera& camera, const Pose& player, const Pose& from,
                             const Pose& to, double turn, double radius, Layer layer)
{
    const Vector3 centre = at_level(player.position, to.position.z), start = at_level(from.position, centre.z);
    const double reach = std::hypot(start.x - centre.x, start.y - centre.y), began = bearing(centre, start);
    const Vector3 end = round(centre, reach, began + turn);
    if (layer == Layer::text)
    {
        if (const auto at = camera.project(round(end, radius, began + turn)))
            label(g, *at, "z " + signed_text(std::round(turn), 0) + juce::String::fromUTF8(DEGREE),
                  juce::Colour(colours::AXIS_Z), false);
        return;
    }
    // the vertical axis's ring round the player, the part swept filled
    g.setColour(axis(colours::AXIS_Z));
    stroke(g, level_arc(camera, centre, reach, 0.0, 360.0), false);
    juce::Path swept = level_arc(camera, centre, reach, began, turn);
    if (const auto middle = camera.project(centre); middle && !swept.isEmpty())
    {
        swept.lineTo(*middle);
        swept.closeSubPath();
        g.setColour(juce::Colour(colours::AXIS_Z).withAlpha(room_view::GUIDE_SWEEP_ALPHA));
        g.fillPath(swept);
    }
    footprint(g, camera, start, radius, true);
    g.setColour(colour(true));
    stroke(g, joined(camera, {centre, start}), true);
    g.setColour(juce::Colour(colours::AXIS_Z));
    stroke(g, joined(camera, {centre, end}), false);
    stroke(g, level_arc(camera, centre, reach, began, turn), false);
    plumb(g, camera, to.position);
}

void StandGuides::paint_height(juce::Graphics& g, const RoomCamera& camera, const Pose& pose, double radius,
                               const HeightRange& heights, double at_elbow, Layer layer)
{
    // beside the instrument, to its right as the eyes see it
    const Vector3& eyes = camera.eyes();
    const double ahead_x = pose.position.x - eyes.x, ahead_y = pose.position.y - eyes.y;
    const double ahead = std::hypot(ahead_x, ahead_y);
    if (ahead <= 0.0)
        return;
    const double aside = radius + room_view::GUIDE_ASIDE;
    const double x = pose.position.x + aside * ahead_y / ahead, y = pose.position.y - aside * ahead_x / ahead;
    const auto at = [&](double z) { return camera.project(Vector3{x, y, z}); };
    const auto elbow = at(at_elbow), now = at(pose.position.z);
    if (layer == Layer::text)
    {
        if (elbow)
            label(g, {elbow->x - room_view::GUIDE_TICK_LENGTH, elbow->y}, "elbow", colour(true), true);
        if (now)
            label(g, {now->x + room_view::GUIDE_BAND, now->y}, "z " + metres(pose.position.z), colour(false),
                  false);
        return;
    }
    const double top = std::max({heights.highest, pose.position.z, at_elbow}) + room_view::GUIDE_TICK;
    const auto rule = camera.project(Vector3{x, y, 0.0}, Vector3{x, y, top});
    if (!rule)
        return;
    // the heights it may stand at, along the rule
    if (const auto low = at(heights.lowest), high = at(heights.highest); low && high)
    {
        g.setColour(juce::Colour(colours::ACCENT).withAlpha(room_view::GUIDE_BAND_ALPHA));
        g.drawLine({*low, *high}, room_view::GUIDE_BAND);
    }
    g.setColour(axis(colours::AXIS_Z));
    g.drawLine(*rule, borders::RING);
    const int ticks = static_cast<int>(top / room_view::GUIDE_TICK);
    for (int k = 0; k <= ticks; ++k)
        if (const auto tick = at(k * room_view::GUIDE_TICK))
        {
            const float length = room_view::GUIDE_TICK_LENGTH * (k % 10 == 0 ? 2.0f : 1.0f);
            g.drawLine(tick->x - length / 2.0f, tick->y, tick->x + length / 2.0f, tick->y, borders::HAIRLINE);
        }
    if (elbow)
    {
        g.setColour(colour(true));
        g.drawLine(elbow->x - room_view::GUIDE_TICK_LENGTH, elbow->y, elbow->x, elbow->y, borders::RING);
    }
    plumb(g, camera, pose.position);
    // the instrument's height, joined to it
    if (now)
    {
        g.setColour(colour(false));
        stroke(g, joined(camera, {pose.position, Vector3{x, y, pose.position.z}}), true);
        g.fillEllipse(juce::Rectangle<float>(room_view::GUIDE_BAND * 2.0f, room_view::GUIDE_BAND * 2.0f)
                          .withCentre(*now));
    }
}
} // namespace grms::ui
