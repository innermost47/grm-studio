// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// Schroeder all-pass (z^-M - g) / (1 - g z^-M) whose inner delay is absorbent (Jot, 1992): inside a line's loop it adds
// M modes and dense echoes, and since that delay loses what its length takes, like every other delay of the network,
// the room's decay stays the one it was designed for. Ported from GRM Monolith.
#pragma once

#include "constants/room_tail.hpp"
#include "models/absorption_settings.hpp"
#include "modules/reverb/absorbent_delay.hpp"

namespace grms
{
class AbsorbentAllpass
{
public:
    void prepare(int capacity) { delay_.prepare(capacity, room_tail::DECAY_DIFFUSER_MIN_LENGTH); }
    void reset(double length, double loss_gain) { delay_.reset(length, loss_gain); }

    double process(double x, double length, double gain, const AbsorptionSettings& loss)
    {
        const double delayed = delay_.read(length, loss);
        const double fed = x + gain * delayed;
        delay_.write(fed);
        return delayed - gain * fed;
    }

private:
    AbsorbentDelay delay_;
};
} // namespace grms
