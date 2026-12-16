// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once

namespace grms::handpan
{
// the outline of one tone field, as measured: its major and minor axes (m)
struct MeasuredFieldAxes
{
    const char* note; // spelled, "C#4"
    double major;
    double minor;
};
} // namespace grms::handpan
