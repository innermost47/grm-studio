// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once

namespace grms
{
// where a touch lands on the body it touches, in that body's own extent (-1..1). On a hand pan's tone field: x along
// its long axis, y along its short axis, (0, 0) the apex of its dome, the 'D' sweet spot [A15]
struct TouchPoint
{
    double x = 0.0, y = 0.0;

    bool operator==(const TouchPoint&) const = default;
};
} // namespace grms
