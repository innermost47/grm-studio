// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// How a source radiates around itself: the pressure it sends toward a direction, over the pressure it sends along its
// axis, at a frequency. Each instrument gives its own; read on the solver thread only, when a path is designed.
#pragma once

#include "models/vector3.hpp"

namespace grms
{
class Directivity
{
public:
    virtual ~Directivity() = default;

    // `direction`: a unit vector in the source's own axes (x its axis, y its left, z its top)
    virtual double gain(double frequency, const Vector3& direction) const = 0;
};
} // namespace grms
