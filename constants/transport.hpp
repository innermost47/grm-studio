// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// The studio's own clock: its tempo. Choices of GRM Hand Pan v0.2.3 (constants/sequencer.hpp there).
#pragma once

namespace grms::transport
{
inline constexpr double TEMPO_DEFAULT = 90.0; // BPM
inline constexpr double TEMPO_MIN = 30.0;
inline constexpr double TEMPO_MAX = 240.0;
inline constexpr double SECONDS_PER_MINUTE = 60.0;
} // namespace grms::transport
