// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// Where a player's hands aim on a hand pan standing in the room: each field's centre on the shell
// (instruments/handpan/shell_layout.hpp) moved and turned with the instrument, as wide as its plate.
#pragma once

#include <cmath>
#include <cstddef>
#include <numbers>
#include <vector>

#include "instruments/handpan/shell_layout.hpp"
#include "models/handpan/sound_model.hpp"
#include "models/pose.hpp"
#include "models/touch_target.hpp"
#include "scene/geometry/frame.hpp"

namespace grms
{
class HandpanTargets
{
public:
    // the fields of `sound` (the ding first) standing at `pose`
    static std::vector<TouchTarget> of(const handpan::SoundModel& sound, const Pose& pose)
    {
        const Frame frame(pose);
        const std::vector<Pose> points = handpan::ShellLayout::points(sound);
        std::vector<TouchTarget> targets;
        for (int f = 0; f < sound.field_count; ++f)
        {
            const auto i = static_cast<std::size_t>(f);
            targets.push_back({frame.to_room(points[i].position),
                               2.0 * std::sqrt(sound.fields[i].area / std::numbers::pi)});
        }
        return targets;
    }
};
} // namespace grms
