// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once

namespace grms::handpan
{
// the three lowest modes of one tone field, as measured: (0,1), (1,1)a, (1,1)b in Hz
struct MeasuredToneField
{
    const char* note;
    double fundamental;
    double octave;
    double compound_fifth;
};
} // namespace grms::handpan
