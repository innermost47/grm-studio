// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once

namespace grms::handpan
{
// a recorded note, measured as the model is (instruments/handpan/mode_level_meter.hpp)
struct RecordedNote
{
    const char* name;
    int note;       // MIDI
    double octave;  // dB
    double fifth;   // dB
    double untuned; // dB
    double attack;  // dB: the rms above every mode around the onset, against the fundamental's amplitude
};
} // namespace grms::handpan
