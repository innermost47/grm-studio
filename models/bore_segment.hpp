// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// A piece of an air column: a truncated cone from its entry (the side of the player) to its exit, a cylinder when both
// diameters are the same.
#pragma once

namespace grms
{
struct BoreSegment
{
    double length;         // m
    double entry_diameter; // m
    double exit_diameter;  // m

    bool operator==(const BoreSegment&) const = default;
};
} // namespace grms
