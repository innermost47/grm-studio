// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "app/room/hand_pan_figure.hpp"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <numbers>

#include "constants/handpan/body.hpp"
#include "constants/ui/colours.hpp"
#include "constants/ui/room_view.hpp"
#include "constants/ui/sizes.hpp"
#include "instruments/handpan/shell_layout.hpp"
#include "scene/geometry/frame.hpp"

namespace grms::ui
{
namespace
{
constexpr double RIM = handpan::DING_SHELL_DIAMETER / 2.0;
} // namespace

HandPanFigure::HandPanFigure(const handpan::SoundModel& sound, const Pose& pose) : pose_(pose)
{
    const Frame frame(pose);
    const std::vector<Pose> points = handpan::ShellLayout::points(sound);
    for (int f = 0; f < sound.field_count; ++f)
    {
        const auto i = static_cast<std::size_t>(f);
        centres_.push_back(frame.to_room(points[i].position));
        radii_.push_back(std::sqrt(sound.fields[i].area / std::numbers::pi));
        notes_.push_back(sound.fields[i].note);
    }
}

Vector3 HandPanFigure::top() const
{
    return {pose_.position.x, pose_.position.y, pose_.position.z + handpan::HANG_HEIGHT / 2.0};
}

juce::Path HandPanFigure::circle(const RoomCamera& camera, const Vector3& centre, double radius)
{
    juce::Path path;
    bool started = false;
    for (int k = 0; k <= room_view::CIRCLE_POINTS; ++k)
    {
        const double a = 2.0 * std::numbers::pi * k / room_view::CIRCLE_POINTS;
        const std::optional<juce::Point<float>> p =
            camera.project({centre.x + radius * std::cos(a), centre.y + radius * std::sin(a), centre.z});
        if (!p)
            return {};
        if (started)
            path.lineTo(*p);
        else
            path.startNewSubPath(*p);
        started = true;
    }
    path.closeSubPath();
    return path;
}

void HandPanFigure::paint(juce::Graphics& g, const RoomCamera& camera, float glow) const
{
    const juce::Colour accent(colours::ACCENT);
    const Vector3 base = pose_.position;
    for (int r = room_view::RINGS; r >= 1; --r)
    {
        const juce::Path ring = circle(camera, base, RIM + r * room_view::RING_SPACING);
        const float fade = 1.0f - static_cast<float>(r - 1) / room_view::RINGS;
        g.setColour(accent.withAlpha(glow * fade));
        g.strokePath(ring, juce::PathStrokeType(borders::RING));
    }
    // the upper shell: level slices of its half ellipsoid, from the rim up to the ding, so the dome hides what is
    // behind it and the fields lie on it
    const double top = handpan::HANG_HEIGHT / 2.0;
    const juce::Colour body = juce::Colour(colours::RAISED)
                                  .overlaidWith(accent.withAlpha(room_view::SHELL_TINT + room_view::SHELL_GLOW * glow));
    for (int k = 0; k < room_view::DOME_SLICES; ++k)
    {
        const double height = top * k / room_view::DOME_SLICES;
        const double radius = RIM * std::sqrt(1.0 - (height / top) * (height / top));
        const juce::Path slice = circle(camera, {base.x, base.y, base.z + height}, radius);
        g.setColour(body);
        g.fillPath(slice);
        if (k == 0)
        {
            g.setColour(accent);
            g.strokePath(slice, juce::PathStrokeType(borders::RING));
        }
    }
    for (std::size_t f = 0; f < centres_.size(); ++f)
    {
        const juce::Path field = circle(camera, centres_[f], radii_[f] * room_view::FIELD_DRAWN);
        g.setColour(juce::Colour(colours::PANEL));
        g.fillPath(field);
        g.setColour(accent);
        g.strokePath(field, juce::PathStrokeType(borders::HAIRLINE));
    }
}

std::optional<int> HandPanFigure::field_under(juce::Point<float> point, const RoomCamera& camera) const
{
    std::optional<int> note;
    float nearest = 0.0f;
    for (std::size_t f = 0; f < centres_.size(); ++f)
        if (circle(camera, centres_[f], radii_[f] * room_view::FIELD_DRAWN).contains(point))
        {
            const float scale = camera.scale_at(centres_[f]); // larger: nearer the eyes
            if (!note || scale > nearest)
            {
                note = notes_[f];
                nearest = scale;
            }
        }
    return note;
}

bool HandPanFigure::under(juce::Point<float> point, const RoomCamera& camera) const
{
    return circle(camera, pose_.position, RIM + room_view::RINGS * room_view::RING_SPACING).contains(point);
}
} // namespace grms::ui
