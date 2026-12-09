// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// A position around the listener's head, as SOFA (AES69) gives it: azimuth counterclockwise from straight ahead (90 the
// left ear), elevation up from the horizontal plane, both in degrees, and the distance from the centre of the head.
#pragma once

namespace grms
{
struct SphericalPosition
{
    double azimuth = 0.0;   // degrees
    double elevation = 0.0; // degrees
    double distance = 0.0;  // m
};
} // namespace grms
