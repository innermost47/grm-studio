// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once

namespace grms::handpan
{
// one mode of a field, as measured: its ratio to the fundamental and the spread of that ratio, and how it radiates
// (0 monopole, 1 dipole, 2 quadrupole)
struct FieldModeShape
{
    const char* name;
    double ratio;
    double spread;
    int multipole_order;
};
} // namespace grms::handpan
