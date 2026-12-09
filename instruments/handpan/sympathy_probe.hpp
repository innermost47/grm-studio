// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// A D4 strike on a D Kurd, with its neighbours and alone (the neighbours damped), the instrument mistuned by a spread:
// what [A15] Table 4.7 measured. The fields are solved once; the coupling rate changes only which modes exchange and
// how fast.
#pragma once

#include <cmath>
#include <cstddef>

#include "constants/handpan/calibration.hpp"
#include "constants/handpan/scales.hpp"
#include "constants/handpan/sympathy.hpp"
#include "instruments/handpan/calibration_strike.hpp"
#include "instruments/handpan/handpan_model.hpp"
#include "models/handpan/calibration.hpp"
#include "models/handpan/participation.hpp"
#include "models/handpan/settings.hpp"
#include "modules/couplings/coupling_finder.hpp"

namespace grms::handpan
{
class SympathyProbe
{
public:
    SympathyProbe(const Participation& participation, double spread)
    {
        const Calibration calibration{participation, 0.0, spread};
        Settings all, alone;
        all.notes.assign(D_KURD.begin(), D_KURD.end());
        alone.notes = {SYMPATHY_PROBE_NOTE};
        all_ = HandpanModel::solve(all, CALIBRATION_SAMPLE_RATE, calibration);
        alone_energy_ = energy(HandpanModel::solve(alone, CALIBRATION_SAMPLE_RATE, calibration).sound());
    }

    // the energy (dB) the strike gains when the other fields are free to sing, at coupling rate g
    double energy_gain(double coupling_rate) const
    {
        SoundModel sound = all_.sound();
        sound.couplings = find_couplings<static_cast<std::size_t>(MAX_COUPLINGS)>(
            HandpanModel::mode_frequencies(all_.fields()), coupling_rate, SYMPATHY_MIN_EXCHANGE,
            CALIBRATION_SAMPLE_RATE);
        return 10.0 * std::log10(energy(sound) / alone_energy_);
    }

private:
    static double energy(const SoundModel& sound)
    {
        return CalibrationStrike::energy(CalibrationStrike::render(sound, SYMPATHY_PROBE_NOTE, SYMPATHY_LISTEN));
    }

    HandpanModel all_;
    double alone_energy_ = 0.0;
};
} // namespace grms::handpan
