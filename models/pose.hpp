// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// Where something stands in the room and which way it faces: a source, or the listener's head. The room's axes are the
// listener's at rest (x ahead, y to the left, z up). Yaw turns to the left about z, pitch raises the front, roll tilts
// toward the right shoulder; they apply in that order (yaw, then pitch, then roll), in degrees.
#pragma once

#include "models/vector3.hpp"

namespace grms
{
struct Pose
{
    Vector3 position; // m
    double yaw = 0.0, pitch = 0.0, roll = 0.0; // degrees

    bool operator==(const Pose&) const = default;
};
} // namespace grms
