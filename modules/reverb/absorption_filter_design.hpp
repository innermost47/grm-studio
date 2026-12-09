// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// An absorption filter (models/absorption_settings.hpp) following a gain curve given in dB at the graphic equalizer's
// design points, on the solver thread: the one-pole low-pass takes the slope between two bands (the air's, steep at
// the top of a large room, more than the equalizer could follow), the graphic equalizer and a broadband gain the rest.
// Ported from GRM Monolith (RoomLossDesign).
#pragma once

#include <cmath>
#include <cstddef>
#include <numbers>

#include "constants/room_tail.hpp"
#include "models/absorption_settings.hpp"
#include "modules/reverb/absorption_filter.hpp"
#include "modules/reverb/graphic_equalizer_design.hpp"

namespace grms
{
class AbsorptionFilterDesign
{
public:
    using DesignGains = GraphicEqualizerDesign::DesignGains;

    // the smallest error in dB everywhere
    static AbsorptionSettings fit(const DesignGains& target, double sample_rate)
    {
        AbsorptionSettings settings;
        const DesignGains residual = after_lowpass(target, sample_rate, settings.pole);
        settings.gain =
            std::pow(10.0, GraphicEqualizerDesign::design_with_gain(residual, sample_rate, settings.eq) / 20.0);
        return settings;
    }

    // the smallest error relative to `total`, the whole loss a delay must meet [PVS19] eq. 13-14
    static AbsorptionSettings fit_relative(const DesignGains& target, const DesignGains& total, double sample_rate)
    {
        AbsorptionSettings settings;
        const DesignGains residual = after_lowpass(target, sample_rate, settings.pole);
        settings.gain = std::pow(
            10.0, GraphicEqualizerDesign::design_relative(residual, total, sample_rate, settings.eq) / 20.0);
        return settings;
    }

    // the pole of the one-pole low-pass whose magnitude at the high band is `drop_db` (< 0) below its unity DC gain:
    // (1 - p)^2 = r (1 - 2 p cos w + p^2), r the power ratio, the root inside the unit circle
    static double lowpass_pole(double drop_db, double sample_rate)
    {
        if (drop_db >= 0.0)
            return 0.0;
        const double r = std::pow(10.0, drop_db / 10.0);
        const double c =
            std::cos(2.0 * std::numbers::pi * room_tail::BAND_CENTRES[room_tail::LOWPASS_HIGH_BAND] / sample_rate);
        const double half = 1.0 - r * c;
        return (half - std::sqrt(half * half - (1.0 - r) * (1.0 - r))) / (1.0 - r);
    }

private:
    // the low-pass takes the target's drop from its low band to its high band; what it leaves for the equalizer
    static DesignGains after_lowpass(const DesignGains& target, double sample_rate, double& pole)
    {
        const std::size_t low = GraphicEqualizerDesign::band_point(room_tail::LOWPASS_LOW_BAND);
        const std::size_t high = GraphicEqualizerDesign::band_point(room_tail::LOWPASS_HIGH_BAND);
        pole = lowpass_pole(target[high] - target[low], sample_rate);
        DesignGains residual;
        for (std::size_t k = 0; k < GraphicEqualizerDesign::POINTS; ++k)
            residual[k] =
                target[k] - AbsorptionFilter::lowpass_db(pole, GraphicEqualizerDesign::frequency(k), sample_rate);
        return residual;
    }
};
} // namespace grms
