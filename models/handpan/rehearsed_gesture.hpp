// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once

#include <cstddef>
#include <cstdint>

#include "models/part_gesture.hpp"

namespace grms::handpan
{
// a gesture of a rehearsal at its sample (instruments/handpan/part_rehearsal.hpp): which pass, which of the player's
// hand pans
struct RehearsedGesture
{
    std::int64_t sample = 0;
    int pass = 0;
    std::size_t pan = 0;
    const PartGesture* gesture = nullptr;
};
} // namespace grms::handpan
