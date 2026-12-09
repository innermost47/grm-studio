// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once

#include <vector>

#include "models/handpan/field_mode.hpp"
#include "models/measured.hpp"

namespace grms::handpan
{
// what a tone field gives the sound
struct ToneField
{
    double fundamental;           // Hz, the note it is tuned to
    Measured effective_radius;    // m, the radius of the plate that rings at the fundamental
    std::vector<FieldMode> modes; // FIELD_MODES modes: the tuned ones, fundamental first, then the untuned
};
} // namespace grms::handpan
