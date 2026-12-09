// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// The frequency-dependent loss of one delay of a room's network (models/absorption_settings.hpp): a one-pole low-pass
// (unity at DC), then a cascade of biquads in direct form I, robust when its coefficients change while it runs.
// Coefficients are read at each call, never copied. Ported from GRM Monolith.
#pragma once

#include <array>
#include <cmath>
#include <complex>
#include <cstddef>
#include <numbers>

#include "constants/room_tail.hpp"
#include "models/biquad_coefficients.hpp"
#include "modules/reverb/graphic_equalizer_design.hpp"

namespace grms
{
class AbsorptionFilter
{
public:
    using Sections = GraphicEqualizerDesign::Sections;

    void reset() { *this = AbsorptionFilter{}; }

    double process(double x, double pole, const Sections& sections)
    {
        lowpass_ = (1.0 - pole) * x + pole * lowpass_;
        x = lowpass_;
        for (std::size_t b = 0; b < room_tail::EQ_SECTIONS; ++b)
        {
            const BiquadCoefficients& c = sections[b];
            const double y = c.b0 * x + c.b1 * x1_[b] + c.b2 * x2_[b] - c.a1 * y1_[b] - c.a2 * y2_[b];
            x2_[b] = x1_[b];
            x1_[b] = x;
            y2_[b] = y1_[b];
            y1_[b] = y;
            x = y;
        }
        return x;
    }

    // the low-pass's magnitude in dB
    static double lowpass_db(double pole, double frequency, double sample_rate)
    {
        const double w = 2.0 * std::numbers::pi * frequency / sample_rate;
        const double power = (1.0 - pole) * (1.0 - pole) / (1.0 - 2.0 * pole * std::cos(w) + pole * pole);
        return 10.0 * std::log10(power);
    }

    // the whole filter's magnitude in dB
    static double response_db(double pole, const Sections& sections, double frequency, double sample_rate)
    {
        return lowpass_db(pole, frequency, sample_rate) +
               GraphicEqualizerDesign::response_db(sections, frequency, sample_rate);
    }

    // the whole filter's group delay in samples: the time a pass through it adds to its delay's, which loses nothing
    // for it unless the loss is designed for it (scene/room/tail_losses.hpp)
    static double group_delay(double pole, const Sections& sections, double frequency, double sample_rate)
    {
        const double w = 2.0 * std::numbers::pi * frequency / sample_rate;
        const std::complex<double> ratio = response(pole, sections, w + GROUP_DELAY_STEP) /
                                           response(pole, sections, w - GROUP_DELAY_STEP);
        return -std::arg(ratio) / (2.0 * GROUP_DELAY_STEP);
    }

private:
    static constexpr double GROUP_DELAY_STEP = 1e-5; // rad/sample, the phase's central difference

    static std::complex<double> response(double pole, const Sections& sections, double w)
    {
        const std::complex<double> z1 = std::polar(1.0, -w), z2 = z1 * z1;
        std::complex<double> h = (1.0 - pole) / (1.0 - pole * z1);
        for (const BiquadCoefficients& c : sections)
            h *= (c.b0 + c.b1 * z1 + c.b2 * z2) / (1.0 + c.a1 * z1 + c.a2 * z2);
        return h;
    }

    double lowpass_ = 0.0;
    std::array<double, room_tail::EQ_SECTIONS> x1_{}, x2_{}, y1_{}, y2_{};
};
} // namespace grms
