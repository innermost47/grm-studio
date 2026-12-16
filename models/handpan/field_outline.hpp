// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once

#include "models/vector3.hpp"

namespace grms::handpan
{
// a tone field as it lies on the shell, in the hand pan's own axes (instruments/handpan/field_outlines.hpp): an
// ellipse about its centre, laid along the shell's surface; its long axis toward the touch points' x, its short axis
// toward their y (models/touch_point.hpp); its dimple at the middle
struct FieldOutline
{
    int note = 0;
    Vector3 centre;        // on the shell, m
    Vector3 normal;        // out of the shell there
    double way = 0.0;      // m from the top along the shell (the ding's 0)
    double azimuth = 0.0;  // radians from x toward y
    double semi_major = 0.0, semi_minor = 0.0;               // m, along the shell
    double dimple_semi_major = 0.0, dimple_semi_minor = 0.0; // m
};
} // namespace grms::handpan
