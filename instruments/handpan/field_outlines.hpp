// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// The tone fields of a hand pan as they lie on its shell, in its own axes (instruments/handpan/shell_layout.hpp):
// each an ellipse about the place it radiates from, as large as its resolved plate, its axes in the measured ratio,
// its dimple at the middle (constants/handpan/body.hpp). What a drawing of the instrument shows, and where a touch
// point (models/touch_point.hpp: x along the long axis, y along the short one, in the field's half axes) lies on it.
// An ellipse is laid along the surface: a ring field's long axis down the shell's meridian, away from the ding, its
// short axis along the shell's parallel (toward y at the player); the ding's about the top, its long axis to the
// player's right, its short one away from them. So a field ends on the shell where its plate ends, curved as it is.
#pragma once

#include <cmath>
#include <cstddef>
#include <numbers>
#include <vector>

#include "constants/angles.hpp"
#include "constants/handpan/body.hpp"
#include "instruments/handpan/shell_layout.hpp"
#include "instruments/handpan/shell_meridian.hpp"
#include "models/handpan/field_outline.hpp"
#include "models/handpan/sound_model.hpp"
#include "models/touch_point.hpp"

namespace grms::handpan
{
class FieldOutlines
{
public:
    // the fields of `sound`, the ding first
    static std::vector<FieldOutline> of(const SoundModel& sound)
    {
        const std::vector<Pose> points = ShellLayout::points(sound);
        const std::vector<double> ways = ShellLayout::ways(sound);
        std::vector<FieldOutline> outlines;
        outlines.reserve(static_cast<std::size_t>(sound.field_count));
        for (int f = 0; f < sound.field_count; ++f)
        {
            const auto i = static_cast<std::size_t>(f);
            FieldOutline o;
            o.note = sound.fields[i].note;
            o.centre = points[i].position;
            o.normal = ShellMeridian::normal(o.centre);
            o.way = ways[i];
            o.azimuth = points[i].yaw * angles::RADIANS_PER_DEGREE;
            o.semi_major = ShellLayout::semi_major(sound, f);
            o.semi_minor = o.semi_major * ShellLayout::axis_ratio(f);
            o.dimple_semi_major = o.semi_major * DIMPLE_SHARE;
            o.dimple_semi_minor = o.semi_minor * DIMPLE_SHARE;
            outlines.push_back(o);
        }
        return outlines;
    }

    // the point of the shell `along` and `across` (m) from a field's centre, along its long and short axes
    static Vector3 on_shell(const FieldOutline& field, double along, double across)
    {
        if (field.way <= 0.0) // the ding: its long axis toward -y, its short one toward +x
            return ShellMeridian::point(std::hypot(along, across), std::atan2(-along, across));
        const double way = field.way + along;
        const double r = ShellMeridian::radius(ShellMeridian::at(way));
        return ShellMeridian::point(way, field.azimuth + (r > 0.0 ? across / r : 0.0));
    }

    // where on the shell a touch point of a field lies
    static Vector3 touched(const FieldOutline& field, TouchPoint point)
    {
        return on_shell(field, point.x * field.semi_major, point.y * field.semi_minor);
    }

    // the touch point of a field at a point of the shell (outside the field past 1)
    static TouchPoint touch_of(const FieldOutline& field, const Vector3& point)
    {
        const double way = ShellMeridian::way_of(point);
        const double azimuth = std::atan2(point.y, point.x);
        if (field.way <= 0.0)
            return {-way * std::sin(azimuth) / field.semi_major, way * std::cos(azimuth) / field.semi_minor};
        const double r = std::hypot(point.x, point.y);
        const double turn = std::remainder(azimuth - field.azimuth, 2.0 * std::numbers::pi);
        return {(way - field.way) / field.semi_major, turn * r / field.semi_minor};
    }
};
} // namespace grms::handpan
