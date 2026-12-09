// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once

#include "models/handpan/participation.hpp"

namespace grms::handpan
{
// what the networks solve from measurements, for the model to play: how strongly a strike excites each kind of mode,
// how fast two modes of different fields at the same frequency exchange their energy, and how far an instrument's
// overtones stray from their ratios
struct Calibration
{
    Participation participation;
    double coupling_rate = 0.0;    // g, 1/s
    double mistuning_spread = 0.0; // relative, rms
};
} // namespace grms::handpan
