// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once

namespace grms
{
// two modes of different bodies that sing together: their exact exchange over one sample (a rotation of their complex
// amplitudes by g / sample rate, which keeps their total energy)
struct ModeCoupling
{
    int body_a = 0, mode_a = 0, body_b = 0, mode_b = 0;
    double cos_angle = 1.0, sin_angle = 0.0;
};
} // namespace grms
