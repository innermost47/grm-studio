// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// The steps a roll shows, the first (played first, at the bottom) to the last.
#pragma once

namespace grms::ui
{
struct StepRange
{
    int first = 0, last = -1; // inclusive; empty when last < first
};
} // namespace grms::ui
