// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// A frequency found in a band, and its level.
#pragma once

namespace grms
{
struct SpectralPeak
{
    double frequency; // Hz
    double level;     // dB, relative (Hann-windowed Goertzel energy)
};
} // namespace grms
