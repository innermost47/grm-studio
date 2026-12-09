// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once

namespace grms::handpan
{
// the levels of a note's modes against its fundamental, as a microphone hears them (dB)
struct ModeLevels
{
    double fundamental_frequency = 0.0; // Hz, as found
    double octave = 0.0;
    double fifth = 0.0;
    double untuned = 0.0; // the strongest peak 6.5-9.5 times the fundamental
    double untuned_band_floor = 0.0;
    double attack = 0.0; // the rms above every mode around the onset, against the fundamental's amplitude
};
} // namespace grms::handpan
