// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// A point or a direction in the listener's frame: x straight ahead, y to the left, z up (the axes of SOFA, AES69).
#pragma once

namespace grms
{
struct Vector3
{
    double x = 0.0, y = 0.0, z = 0.0;

    bool operator==(const Vector3&) const = default;
};
} // namespace grms
