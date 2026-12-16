// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// One hand pan's engine as its player reaches it (instruments/handpan/handpan_player.hpp), for tests that drive the
// engine by hand.
#pragma once

#include <cstddef>

#include "instruments/handpan/handpan_engine.hpp"
#include "models/handpan/sound_model.hpp"
#include "models/touch_point.hpp"

namespace grms::test
{
struct OnePan
{
    handpan::HandpanEngine& engine;
    const handpan::SoundModel& model;

    std::size_t count() const { return 1; }
    const handpan::SoundModel* sound(std::size_t pan) const { return pan == 0 ? &model : nullptr; }
    void strike(std::size_t, int note, int velocity, TouchPoint point, Hand) { engine.strike(note, velocity, point); }
    void lay(std::size_t, int note, TouchPoint point, double force, Hand) { engine.lay(note, point, force); }
    void lift(std::size_t, int note) { engine.lift(note); }
};
} // namespace grms::test
