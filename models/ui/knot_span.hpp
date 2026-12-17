// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// A stretch of a part's Feel lanes chosen on a roll (app/roll/didgeridoo_roll.hpp): its first knot and how many
// (models/feel/feel_lanes.hpp); none chosen when it counts none.
#pragma once

#include <cstddef>

namespace grms::ui
{
struct KnotSpan
{
    std::size_t first = 0, count = 0;

    bool empty() const { return count == 0; }
    std::size_t end() const { return first + count; }
    bool operator==(const KnotSpan&) const = default;
};
} // namespace grms::ui
