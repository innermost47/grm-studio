// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// Where the hand pan radiates from, in its own axes (models/instrument_placement.hpp): the origin on its axis, halfway
// up; x the way its player faces, y the player's left, z up. The ding at the top of the upper shell; the ring's fields
// laid as the stereo layout lays them (instruments/handpan/stereo_layout.hpp: the lowest toward the player, up the
// scale on their left, on their right...), their centres between the ding's edge and the rim
// (constants/handpan/body.hpp), each facing out of the shell; the Gu at the middle of the lower shell, facing down.
// One pose per output of the engine's points (instruments/handpan/handpan_engine.hpp): each field, then the Gu.
#pragma once

#include <cmath>
#include <cstddef>
#include <numbers>
#include <vector>

#include "constants/angles.hpp"
#include "constants/handpan/body.hpp"
#include "instruments/handpan/stereo_layout.hpp"
#include "models/handpan/sound_model.hpp"
#include "models/pose.hpp"

namespace grms::handpan
{
class ShellLayout
{
public:
    // the radiating points of `sound` (its fields the ding first)
    static std::vector<Pose> points(const SoundModel& sound)
    {
        const auto fields = static_cast<std::size_t>(sound.field_count);
        std::vector<int> notes(fields);
        for (std::size_t f = 0; f < fields; ++f)
            notes[f] = sound.fields[f].note;
        const double rim = DING_SHELL_DIAMETER / 2.0, top = HANG_HEIGHT / 2.0;
        const double ding_radius = fields > 0 ? std::sqrt(sound.fields[0].area / std::numbers::pi) : 0.0;
        const double ring = ding_radius + RING_SHARE_FROM_DING * (rim - ding_radius);
        const std::vector<double> angles = StereoLayout::angles(notes);

        std::vector<Pose> points;
        points.reserve(fields + 1);
        for (std::size_t f = 0; f < fields; ++f)
        {
            const double r = f == 0 ? 0.0 : ring;
            const double angle = f < angles.size() ? angles[f] : 0.0;
            // toward the player at 0 (-x), on their right for a positive angle (-y)
            const double x = -r * std::cos(angle), y = -r * std::sin(angle);
            const double z = top * std::sqrt(1.0 - (r / rim) * (r / rim));
            // the shell's normal: the gradient of (r / rim)^2 + (z / top)^2
            const double elevation = std::atan2(z / (top * top), r / (rim * rim));
            points.push_back({{x, y, z},
                              std::atan2(y, x) / angles::RADIANS_PER_DEGREE,
                              elevation / angles::RADIANS_PER_DEGREE,
                              0.0});
        }
        points.push_back({{0.0, 0.0, -top}, 0.0, -90.0, 0.0});
        return points;
    }
};
} // namespace grms::handpan
