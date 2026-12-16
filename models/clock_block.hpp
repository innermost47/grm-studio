// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once

namespace grms
{
// one audio block in the song (GRM Hand Pan)
struct ClockBlock
{
    bool playing = false;
    double start_beat = 0.0; // quarter notes from the song's start
    double tempo = 0.0;      // BPM
    double beats_per_sample = 0.0;
    bool jumped = false; // the clock moved elsewhere at this block's start (session/transport.hpp locate)
};
} // namespace grms
