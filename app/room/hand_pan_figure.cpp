// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "app/room/hand_pan_figure.hpp"

#include <algorithm>
#include <cmath>
#include <numbers>

#include "constants/finger.hpp"
#include "constants/handpan/body.hpp"
#include "constants/ui/colours.hpp"
#include "constants/ui/roll.hpp"
#include "constants/ui/room_view.hpp"
#include "constants/ui/sizes.hpp"
#include "instruments/handpan/field_outlines.hpp"
#include "instruments/handpan/hit_place.hpp"
#include "instruments/handpan/pattern_compiler.hpp"
#include "kit/vector_math.hpp"

namespace grms::ui
{
namespace
{
constexpr double RIM = handpan::DING_SHELL_DIAMETER / 2.0;
} // namespace

HandPanFigure::HandPanFigure(const handpan::SoundModel& sound, const Pose& pose, std::size_t instrument)
    : pose_(pose), frame_(pose), instrument_(instrument), fields_(handpan::FieldOutlines::of(sound))
{
}

Vector3 HandPanFigure::top() const
{
    return {pose_.position.x, pose_.position.y, pose_.position.z + handpan::HANG_HEIGHT / 2.0};
}

juce::Path HandPanFigure::circle(const RoomCamera& camera, const Vector3& centre, double radius)
{
    juce::Path path;
    for (int k = 0; k <= room_view::CIRCLE_POINTS; ++k)
    {
        const double a = 2.0 * std::numbers::pi * k / room_view::CIRCLE_POINTS;
        const std::optional<juce::Point<float>> p =
            camera.project({centre.x + radius * std::cos(a), centre.y + radius * std::sin(a), centre.z});
        if (!p)
            return {};
        if (k == 0)
            path.startNewSubPath(*p);
        else
            path.lineTo(*p);
    }
    path.closeSubPath();
    return path;
}

juce::Path HandPanFigure::patch(const RoomCamera& camera, const handpan::FieldOutline& field, double along,
                                double across, double half_along, double half_across) const
{
    juce::Path path;
    for (int k = 0; k <= room_view::CIRCLE_POINTS; ++k)
    {
        const double a = 2.0 * std::numbers::pi * k / room_view::CIRCLE_POINTS;
        const std::optional<juce::Point<float>> p =
            shown(camera, field, along + half_along * std::cos(a), across + half_across * std::sin(a));
        if (!p)
            return {};
        if (k == 0)
            path.startNewSubPath(*p);
        else
            path.lineTo(*p);
    }
    path.closeSubPath();
    return path;
}

std::optional<juce::Point<float>> HandPanFigure::shown(const RoomCamera& camera, const handpan::FieldOutline& field,
                                                      double along, double across) const
{
    return camera.project(frame_.to_room(handpan::FieldOutlines::on_shell(field, along, across)));
}

juce::Path HandPanFigure::segment(const RoomCamera& camera, const handpan::FieldOutline& field, TouchPoint from,
                                  TouchPoint to) const
{
    juce::Path line;
    const auto start = shown(camera, field, from.x * field.semi_major, from.y * field.semi_minor);
    const auto end = shown(camera, field, to.x * field.semi_major, to.y * field.semi_minor);
    if (start && end)
        line.addLineSegment({*start, *end}, 0.0f);
    return line;
}

std::vector<std::size_t> HandPanFigure::seen(const RoomCamera& camera) const
{
    std::vector<std::size_t> order;
    std::vector<double> distance(fields_.size());
    for (std::size_t f = 0; f < fields_.size(); ++f)
    {
        const Vector3 centre = frame_.to_room(fields_[f].centre);
        const Vector3 out =
            VectorMath::subtract(frame_.to_room(VectorMath::add(fields_[f].centre, fields_[f].normal)), centre);
        const Vector3 to_eyes = VectorMath::subtract(camera.eyes(), centre);
        distance[f] = VectorMath::length(to_eyes);
        if (VectorMath::dot(out, to_eyes) > 0.0) // facing the eyes
            order.push_back(f);
    }
    std::sort(order.begin(), order.end(), [&](std::size_t a, std::size_t b) { return distance[a] > distance[b]; });
    return order;
}

void HandPanFigure::paint_rings(juce::Graphics& g, const RoomCamera& camera, float glow) const
{
    const juce::Colour accent(colours::ACCENT);
    for (int r = room_view::RINGS; r >= 1; --r)
    {
        const juce::Path ring = circle(camera, pose_.position, RIM + r * room_view::RING_SPACING);
        const float fade = 1.0f - static_cast<float>(r - 1) / room_view::RINGS;
        g.setColour(accent.withAlpha(glow * fade));
        g.strokePath(ring, juce::PathStrokeType(borders::RING));
    }
}

void HandPanFigure::paint(juce::Graphics& g, const RoomCamera& camera, float glow, const TouchMarks& marks) const
{
    const juce::Colour accent(colours::ACCENT);
    // the upper shell, slice by slice from the rim up, so the dome hides what is behind it and the fields lie on it
    const juce::Colour body = juce::Colour(colours::RAISED)
                                  .overlaidWith(accent.withAlpha(room_view::SHELL_TINT + room_view::SHELL_GLOW * glow));
    for (int k = 0; k < room_view::DOME_SLICES; ++k)
    {
        const juce::Path slice = dome_slice(camera, k);
        g.setColour(body);
        g.fillPath(slice);
        if (k == 0)
        {
            g.setColour(accent);
            g.strokePath(slice, juce::PathStrokeType(borders::RING));
        }
    }
    for (const std::size_t f : seen(camera))
    {
        paint_field(g, camera, fields_[f]);
        paint_marks(g, camera, fields_[f], marks);
    }
}

void HandPanFigure::paint_field(juce::Graphics& g, const RoomCamera& camera, const handpan::FieldOutline& field) const
{
    const juce::Colour accent(colours::ACCENT);
    const juce::Path outline = patch(camera, field, 0.0, 0.0, field.semi_major, field.semi_minor);
    g.setColour(juce::Colour(colours::PANEL));
    g.fillPath(outline);
    g.setColour(accent);
    g.strokePath(outline, juce::PathStrokeType(borders::HAIRLINE));
    const juce::Path dimple = patch(camera, field, 0.0, 0.0, field.dimple_semi_major, field.dimple_semi_minor);
    g.setColour(juce::Colour(colours::RAISED).overlaidWith(accent.withAlpha(room_view::DIMPLE_TINT)));
    g.fillPath(dimple);
    g.setColour(accent.withAlpha(room_view::DIMPLE_TINT));
    g.strokePath(dimple, juce::PathStrokeType(borders::HAIRLINE));
}

void HandPanFigure::paint_marks(juce::Graphics& g, const RoomCamera& camera, const handpan::FieldOutline& field,
                                const TouchMarks& marks) const
{
    const double a = field.semi_major, b = field.semi_minor;
    // a mark's shape at a touch point, its radius a share of the field's half axes
    const auto mark = [&](TouchPoint at, double share) {
        return patch(camera, field, at.x * a, at.y * b, share * a, share * b);
    };
    // a mark's bar or cross arm through it, `turn` across for each step along, inset at each end
    const auto arm = [&](TouchPoint at, double share, double turn) {
        const double reach = share * (1.0 - 2.0 * static_cast<double>(roll::MUTE_INSET)) / std::hypot(1.0, turn);
        return segment(camera, field, {at.x - reach, at.y - turn * reach}, {at.x + reach, at.y + turn * reach});
    };
    for (const StrikeMark& strike : marks.strikes())
    {
        if (strike.instrument != instrument_ || strike.note != field.note)
            continue;
        const double progress = std::clamp(strike.age / room_view::STRIKE_SECONDS, 0.0, 1.0);
        const auto fading = static_cast<float>(1.0 - progress);
        const double size = handpan::PatternCompiler::hit_size(strike.velocity);
        const double share = handpan::HitPlace::hit_fraction(size);
        if (strike.refused || !strike.hand) // hollow, ringed and crossed, as the roll's
        {
            g.setColour(juce::Colour(colours::REFUSED).withAlpha(fading));
            g.strokePath(mark(strike.point, share), juce::PathStrokeType(borders::RING));
            for (const double turn : {1.0, -1.0})
                g.strokePath(arm(strike.point, share, turn), juce::PathStrokeType(borders::RING));
            continue;
        }
        const juce::Colour colour(colours::of_hand(*strike.hand));
        g.setColour(colour.withAlpha(room_view::STRIKE_ALPHA * fading));
        g.fillPath(mark(strike.point, share));
        g.setColour(colour.withAlpha(room_view::RIPPLE_ALPHA * fading));
        g.strokePath(mark(strike.point, share + (1.0 - share) * size * progress), juce::PathStrokeType(borders::RING));
    }
    // the fingers laid over the strikes
    for (const FingerMark& finger : marks.fingers())
    {
        if (finger.instrument != instrument_ || finger.note != field.note)
            continue;
        const juce::Colour colour(colours::of_hand(finger.hand));
        const double share = handpan::HitPlace::hit_fraction(0.0);
        const double pressed =
            std::clamp((finger.force - finger::FORCE_MIN) / (finger::FORCE_MAX - finger::FORCE_MIN), 0.0, 1.0);
        g.setColour(colour.withAlpha(room_view::FINGER_RING_ALPHA));
        g.strokePath(mark(finger.point, share * (1.0 + room_view::FINGER_RING_REACH * pressed)),
                     juce::PathStrokeType(borders::RING));
        g.setColour(colour);
        g.fillPath(mark(finger.point, share));
        g.setColour(juce::Colour(colours::WINDOW));
        g.strokePath(arm(finger.point, share, 0.0), juce::PathStrokeType(borders::RING));
    }
}

std::optional<int> HandPanFigure::field_under(juce::Point<float> point, const RoomCamera& camera) const
{
    const std::vector<std::size_t> order = seen(camera);
    for (auto f = order.rbegin(); f != order.rend(); ++f) // the nearest first
    {
        const handpan::FieldOutline& field = fields_[*f];
        if (patch(camera, field, 0.0, 0.0, field.semi_major, field.semi_minor).contains(point))
            return field.note;
    }
    return std::nullopt;
}

juce::Path HandPanFigure::dome_slice(const RoomCamera& camera, int k) const
{
    // a level slice of its half ellipsoid, `k` of DOME_SLICES from the rim up to the ding
    const double top = handpan::HANG_HEIGHT / 2.0;
    const double height = top * k / room_view::DOME_SLICES;
    const double radius = RIM * std::sqrt(1.0 - (height / top) * (height / top));
    const Vector3& base = pose_.position;
    return circle(camera, {base.x, base.y, base.z + height}, radius);
}

bool HandPanFigure::under(juce::Point<float> point, const RoomCamera& camera) const
{
    // its rings, or its dome (seen from the side, the dome rises above the rings' thin ellipse)
    if (circle(camera, pose_.position, RIM + room_view::RINGS * room_view::RING_SPACING).contains(point))
        return true;
    for (int k = 0; k < room_view::DOME_SLICES; ++k)
        if (dome_slice(camera, k).contains(point))
            return true;
    return false;
}
} // namespace grms::ui
