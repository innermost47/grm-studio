// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once

namespace grms
{
// one mode, ready for a damped complex oscillator (modules/resonators/modal_bank.hpp): its rotation per sample, its
// angular frequency and decay rate (velocity z, acceleration (i w - a) z), and the air it moves per unit of velocity
struct ModalMode
{
    double rotation_re = 0.0, rotation_im = 0.0; // exp((i w - a) / sample rate)
    double angular_frequency = 0.0;               // w, rad/s
    double decay_rate = 0.0;                      // a, 1/s
    double radiating_area = 0.0;                  // m2: the moving area times the mode's radiation factor
};
} // namespace grms
