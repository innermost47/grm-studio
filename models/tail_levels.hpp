// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// How a room's network rings, by octave of constants/room_tail.hpp, measured by the solver on its impulse response
// (scene/room/tail_calibration.hpp): each output read as a noise of variance K exp(-a n) per sample, per unit sent,
// and the two outputs' covariance on the same scale. [MF09] wants r1 and r2 uncorrelated and of equal power; at low
// frequency in a small room every line rings nearly in phase and they are not: the ear filters undo what is measured
// here (scene/listener/tail_ears_design.hpp). 0 in an octave beyond Nyquist.
#pragma once

#include <array>
#include <cstddef>

#include "constants/room_tail.hpp"

namespace grms
{
struct TailLevels
{
    std::array<double, room_tail::BANDS> first{};  // r1
    std::array<double, room_tail::BANDS> second{}; // r2
    std::array<double, room_tail::BANDS> cross{};  // r1 r2

    // the mean of both outputs' K
    double mean(std::size_t band) const { return 0.5 * (first[band] + second[band]); }

    // how many octaves were measured, from the lowest: those below Nyquist
    std::size_t measured() const
    {
        std::size_t count = 0;
        while (count < room_tail::BANDS && mean(count) > 0.0)
            ++count;
        return count;
    }
};
} // namespace grms
