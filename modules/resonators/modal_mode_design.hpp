// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// A mode as measured or solved (its frequency and T60) made ready for a damped complex oscillator.
#pragma once

#include <cmath>
#include <numbers>

#include "models/modal_mode.hpp"

namespace grms
{
// the mode at `frequency` (Hz) that falls 60 dB in `t60` (s). Its radiating area is the body's to set: it depends on
// how the mode radiates at its angular frequency (modules/radiation/multipole_radiation.hpp).
inline ModalMode design_modal_mode(double frequency, double t60, double sample_rate)
{
    ModalMode mode;
    mode.angular_frequency = 2.0 * std::numbers::pi * frequency;
    mode.decay_rate = std::log(1000.0) / t60; // -60 dB in T60
    const double decay = std::exp(-mode.decay_rate / sample_rate);
    const double angle = mode.angular_frequency / sample_rate;
    mode.rotation_re = decay * std::cos(angle);
    mode.rotation_im = decay * std::sin(angle);
    return mode;
}
} // namespace grms
