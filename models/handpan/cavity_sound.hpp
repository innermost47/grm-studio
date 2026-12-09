// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once

namespace grms::handpan
{
// the air of the cavity, ready to play: the Gu's plug as a resonator driven by the fields' volume velocity
struct CavitySound
{
    double frequency = 0.0; // Hz
    double quality_factor = 0.0;
};
} // namespace grms::handpan
