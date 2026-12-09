// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once

namespace grms::handpan
{
// a place on a tone field, in its radius (-1..1): x along the field's long axis, y along its short axis; (0, 0) the
// apex of its dome, the 'D' sweet spot [A15]
struct FieldPoint
{
    double x = 0.0, y = 0.0;

    bool operator==(const FieldPoint&) const = default;
};
} // namespace grms::handpan
