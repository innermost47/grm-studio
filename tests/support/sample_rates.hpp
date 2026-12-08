// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once

#include <array>

namespace grms::test
{
// the sample rates a host runs, every rate-dependent module is checked at
inline constexpr std::array<double, 3> SAMPLE_RATES{44100.0, 48000.0, 96000.0};
} // namespace grms::test
