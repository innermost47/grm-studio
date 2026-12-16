// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// One repeat of a section of the piece (models/section.hpp), as the piece plays it: which section, which of its
// repeats, the variant that repeat plays, and where it lies in the piece, in quarter notes.
#pragma once

namespace grms
{
struct RepeatSpan
{
    int section = 0;
    int repeat = 0;
    int variant = 0;
    double start = 0.0, length = 0.0;

    bool operator==(const RepeatSpan&) const = default;
};
} // namespace grms
