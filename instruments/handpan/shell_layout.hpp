// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// Where the hand pan radiates from, in its own axes (models/instrument_placement.hpp): the origin on its axis, halfway
// up; x the way its player faces, y the player's left, z up. The ding at the top of the upper shell; the ring's fields
// laid around it as the stereo layout lays them (instruments/handpan/stereo_layout.hpp: the lowest toward the player,
// up the scale on their left, on their right...). Each field is an ellipse as large as its plate, its axes in the
// measured ratio (constants/handpan/body.hpp), as large as its plate scaled as the measured outlines are
// (instruments/handpan/outline_scale.hpp), the ding's long axis across the player, a ring field's toward the ding:
// a ring field's centre lies along the shell's surface (instruments/handpan/shell_meridian.hpp) halfway between the
// ding's edge and the rim, or as far from the ding as it needs not to reach into it when it is longer than that way.
// Each faces out of the shell; the Gu at the middle of the lower shell, facing down. One pose per output of the
// engine's points (instruments/handpan/handpan_engine.hpp): each field, then the Gu.
#pragma once

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <numbers>
#include <vector>

#include "constants/angles.hpp"
#include "constants/handpan/body.hpp"
#include "instruments/handpan/shell_meridian.hpp"
#include "instruments/handpan/stereo_layout.hpp"
#include "models/handpan/sound_model.hpp"
#include "models/pose.hpp"
#include "solved_handpan_calibration.hpp"

namespace grms::handpan
{
class ShellLayout
{
public:
    // minor over major axis of field `field` (the ding first)
    static double axis_ratio(int field) { return field == 0 ? DING_AXIS_RATIO : RING_FIELD_AXIS_RATIO; }

    // half the long axis of field `field` of `sound`, m: its plate's area, scaled as the measured outlines are, in
    // the measured ratio
    static double semi_major(const SoundModel& sound, int field)
    {
        return solved::OUTLINE_SCALE.value *
               std::sqrt(sound.fields[static_cast<std::size_t>(field)].area / (std::numbers::pi * axis_ratio(field)));
    }

    // the angle of each field of `sound` around the ding, from the player, positive on their right
    static std::vector<double> field_angles(const SoundModel& sound)
    {
        std::vector<int> notes(static_cast<std::size_t>(sound.field_count));
        for (std::size_t f = 0; f < notes.size(); ++f)
            notes[f] = sound.fields[f].note;
        return StereoLayout::angles(notes);
    }

    // how far each field's centre of `sound` lies from the top along the shell, m (the ding's 0)
    static std::vector<double> ways(const SoundModel& sound)
    {
        const std::vector<double> around = field_angles(sound);
        const double ding_major = sound.field_count > 0 ? semi_major(sound, 0) : 0.0;
        const double ding_minor = ding_major * axis_ratio(0);
        const double rim = ShellMeridian::length();
        std::vector<double> ways(static_cast<std::size_t>(sound.field_count), 0.0);
        for (std::size_t f = 1; f < ways.size(); ++f)
        {
            const double angle = f < around.size() ? around[f] : 0.0;
            // the ding's half width that way: its long axis across the player (along y), the angle from the player
            const double along = ding_major * ding_minor /
                                 std::hypot(ding_minor * std::sin(angle), ding_major * std::cos(angle));
            ways[f] = std::max(0.5 * (along + rim), along + semi_major(sound, static_cast<int>(f)));
        }
        return ways;
    }

    // the radiating points of `sound` (its fields the ding first)
    static std::vector<Pose> points(const SoundModel& sound)
    {
        const auto fields = static_cast<std::size_t>(sound.field_count);
        const std::vector<double> around = field_angles(sound);
        const std::vector<double> way = ways(sound);
        std::vector<Pose> points;
        points.reserve(fields + 1);
        for (std::size_t f = 0; f < fields; ++f)
        {
            const double angle = f < around.size() ? around[f] : 0.0;
            const double t = ShellMeridian::at(way[f]);
            const double r = ShellMeridian::radius(t), z = ShellMeridian::height(t);
            // toward the player at 0 (-x), on their right for a positive angle (-y)
            const double x = -r * std::cos(angle), y = -r * std::sin(angle);
            // the shell's normal: the gradient of (r / rim)^2 + (z / top)^2
            const double elevation = std::atan2(z / (ShellMeridian::TOP * ShellMeridian::TOP),
                                                r / (ShellMeridian::RIM * ShellMeridian::RIM));
            points.push_back({{x, y, z},
                              std::atan2(y, x) / angles::RADIANS_PER_DEGREE,
                              elevation / angles::RADIANS_PER_DEGREE,
                              0.0});
        }
        points.push_back({{0.0, 0.0, -ShellMeridian::TOP}, 0.0, -90.0, 0.0});
        return points;
    }
};
} // namespace grms::handpan
