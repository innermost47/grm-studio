// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// The level meter: its zones are the levels broadcasting recommends [BS1726], its fall is the return time of a peak
// programme meter. It shows sample peaks (no integration time): an overload of a digital system is abrupt, even a
// momentary one ([BS1726] considering d).
//
// [BS1726] Rec. ITU-R BS.1726, Signal level of digital audio accompanying television in international programme
//          exchange (2005, editorial amendments 2023): recommends 1 (reference or alignment level, -18 dBFS for the
//          EBU R68), recommends 2 (permitted maximum level, programme peaks 9 dB below full scale).
// [PPM]    IEC 60268-10, Type I peak programme meter: falls back 20 dB in 1.7 s, as reported by the summary of the
//          standard in "Peak programme meter", Wikipedia; the standard's own text (paid) not read.
#pragma once

namespace grms::ui::meter
{
inline constexpr float ALIGNMENT_DBFS = -18.0f;         // [BS1726] recommends 1, EBU R68
inline constexpr float PERMITTED_MAXIMUM_DBFS = -9.0f; // [BS1726] recommends 2
inline constexpr float FALL_DB_PER_SECOND = 20.0f / 1.7f; // [PPM]

// choices of the interface
inline constexpr float FLOOR_DB = -60.0f;      // the bottom of the scale
inline constexpr double HOLD_SECONDS = 1.5;    // a peak's mark stays this long before it falls
inline constexpr double LOAD_WINDOW_SECONDS = 1.0; // the audio thread's load told: the worst callback of this window
inline constexpr float UNLIT_ALPHA = 0.12f;    // the scale's zones, drawn faint where the level is not
} // namespace grms::ui::meter
