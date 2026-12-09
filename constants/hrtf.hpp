// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// The heads the listener hears through: SADIE II V2-2, as its SOFA files state it (read 09/12/2026, docs/hrtf-set.md).
// Source:
//   [SADIE] C. Armstrong et al., "A Perceptual Evaluation of Individual and Non-Individual HRTFs: A Case Study of the
//           SADIE II Database", Applied Sciences (2018), https://doi.org/10.3390/app8112029. Data: University of York,
//           Apache License 2.0, https://zenodo.org/records/12092466.
#pragma once

#include <array>
#include <cstddef>
#include <string_view>

namespace grms::hrtf
{
// every head of SADIE II is measured at the same 8802 directions, 1.2 m from the centre of the head [SADIE]
inline constexpr std::size_t SADIE2_DIRECTIONS = 8802;
inline constexpr double SADIE2_DISTANCE = 1.2; // m

// the rates each head is published at, and the file of each (D1_48K_24bit_256tap_FIR_SOFA.sofa...)
inline constexpr std::array<double, 3> SADIE2_SAMPLE_RATES{44100.0, 48000.0, 96000.0};
inline constexpr std::array<std::string_view, 3> SADIE2_RATE_FILES{
    "_44K_16bit_256tap_FIR_SOFA.sofa", "_48K_24bit_256tap_FIR_SOFA.sofa", "_96K_24bit_512tap_FIR_SOFA.sofa"};
inline constexpr std::array<std::size_t, 3> SADIE2_LENGTHS{256, 256, 512}; // taps

// the heads, in ListenerHead's order: D1 the Neumann KU100, D2 the KEMAR [SADIE]
inline constexpr std::array<std::string_view, 2> SADIE2_HEADS{"D1", "D2"};
inline constexpr std::string_view SADIE2_HEAD_FOLDER = "_HRIR_SOFA";

// what every file's License attribute states
inline constexpr std::string_view SADIE2_LICENSE = "Licensed under the Apache License, Version 2.0";
inline constexpr std::string_view SADIE2_COPYRIGHT = "Copyright 2018, University of York";
} // namespace grms::hrtf
