// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once

#include "models/measured.hpp"

namespace grms::handpan
{
// one mode of a tone field: its frequency (Hz) and T60 (s), each with its relative uncertainty, and how it radiates
struct FieldMode
{
    Measured frequency;
    Measured t60;
    int multipole_order = 0;
};
} // namespace grms::handpan
