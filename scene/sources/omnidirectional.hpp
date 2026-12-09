// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// A source that radiates alike in every direction (a source small against the wavelength).
#pragma once

#include "models/vector3.hpp"
#include "scene/sources/directivity.hpp"

namespace grms
{
class Omnidirectional final : public Directivity
{
public:
    double gain(double, const Vector3&) const override { return 1.0; }
};
} // namespace grms
