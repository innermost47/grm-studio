// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once

#include <array>
#include <cstddef>

#include "constants/handpan/sound.hpp"
#include "models/biquad_coefficients.hpp"
#include "models/modal_mode.hpp"
#include "modules/exciters/finger/finger_kicks.hpp"

namespace grms::handpan
{
// one tone field, ready to play
struct FieldSound
{
    int note = 0;
    double area = 0.0; // m2, the field's effective plate: the air its fundamental pushes into the cavity
    std::array<ModalMode, FIELD_MODE_COUNT> modes{};
    std::array<FingerKicks::Table, FIELD_MODE_COUNT> kicks{}; // m/s per MIDI velocity, each mode
    BiquadCoefficients click_residual; // a high-pass at the field's highest mode: the finger's click above the modes
    int click_tail = 0;                // samples the residual rings once the finger has left
    // 1/s: how much faster each mode decays with a finger laid on its antinode
    std::array<double, FIELD_MODE_COUNT> rest_decay{};
    // kg: the mass each mode moves (the plate's, times the share its shape moves), what a force accelerates
    std::array<double, FIELD_MODE_COUNT> modal_mass{};
    double left_gain = 1.0, right_gain = 1.0; // where the field sounds between the channels
    double position = 0.0; // where it sits, from -1 (the player's left) to +1 (their right): the hand that strikes it
};
} // namespace grms::handpan
