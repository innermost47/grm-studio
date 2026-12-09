// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// The instrument as it is played: the model of these settings, its modes excited as the recordings say, its fields
// singing together as [A15] measured. The calibrations are the ones solved when the studio was built
// (tools/solve_handpan_calibration.cpp): nothing to wait for when it starts.
#pragma once

#include "instruments/handpan/handpan_model.hpp"
#include "models/handpan/calibration.hpp"
#include "models/handpan/settings.hpp"
#include "solved_handpan_calibration.hpp"

namespace grms::handpan
{
class HandpanInstrument
{
public:
    // what the measurements calibrate, as the build solved it
    static Calibration calibration()
    {
        Calibration c;
        c.participation = {solved::OCTAVE, solved::FIFTH, solved::UNTUNED, solved::CLICK};
        c.coupling_rate = solved::COUPLING_RATE;
        c.mistuning_spread = solved::MISTUNING_SPREAD;
        return c;
    }

    static HandpanModel solve(const Settings& settings, double sample_rate)
    {
        return HandpanModel::solve(settings, sample_rate, calibration());
    }
};
} // namespace grms::handpan
