// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// The hand pans of a player as the player reaches them (instruments/handpan/handpan_player.hpp), heard by nobody: what
// is played on them goes nowhere. A player is rehearsed on them, to learn which hand plays each hit
// (instruments/handpan/part_rehearsal.hpp).
#pragma once

#include <cstddef>
#include <utility>
#include <vector>

#include "models/hand.hpp"
#include "models/handpan/sound_model.hpp"
#include "models/touch_point.hpp"

namespace grms::handpan
{
class SilentPans
{
public:
    // each hand pan's model, in the player's order (they outlive this)
    explicit SilentPans(std::vector<const SoundModel*> sounds) : sounds_(std::move(sounds)) {}

    std::size_t count() const { return sounds_.size(); }
    const SoundModel* sound(std::size_t pan) const { return pan < sounds_.size() ? sounds_[pan] : nullptr; }
    void strike(std::size_t, int, int, TouchPoint, Hand) {}
    void lay(std::size_t, int, TouchPoint, double, Hand) {}
    void lift(std::size_t, int) {}

private:
    std::vector<const SoundModel*> sounds_;
};
} // namespace grms::handpan
