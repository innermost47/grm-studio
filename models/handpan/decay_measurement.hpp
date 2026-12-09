// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once

namespace grms::handpan
{
// the T60 of one tuned mode of one tone field: the mode's frequency (Hz), its rank (1 fundamental, 2 octave,
// 3 compound fifth), its T60 (s)
struct DecayMeasurement
{
    double frequency;
    int mode;
    double t60;
};
} // namespace grms::handpan
