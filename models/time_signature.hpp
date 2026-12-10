// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once

#include "constants/parts.hpp"

namespace grms
{
// a part's time signature: so many beats of a note of 1 / denominator in a bar
struct TimeSignature
{
    int numerator = parts::TIME_SIGNATURE_NUMERATOR_DEFAULT;
    int denominator = parts::TIME_SIGNATURE_DENOMINATOR_DEFAULT;

    bool operator==(const TimeSignature&) const = default;
};
} // namespace grms
