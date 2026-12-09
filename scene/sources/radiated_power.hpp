// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// The power a source radiates over the whole sphere, against what it would radiate if it sent everywhere what it
// sends along its axis: the mean of its directivity's squared gain over directions spread evenly
// (scene/geometry/sphere_sampling.hpp). It feeds a room's reverberant field (H. Kuttruff, Room Acoustics: the
// reverberant energy grows with the source's power, the direct sound with its gain toward the listener). 1 for a
// source that radiates alike everywhere. On the solver thread.
#pragma once

#include <vector>

#include "constants/scene.hpp"
#include "models/vector3.hpp"
#include "scene/geometry/sphere_sampling.hpp"
#include "scene/sources/directivity.hpp"

namespace grms
{
class RadiatedPower
{
public:
    explicit RadiatedPower(const Directivity& directivity)
        : directivity_(directivity), directions_(SphereSampling::fibonacci(scene::SPHERE_SAMPLES))
    {
    }

    double at(double frequency) const
    {
        double sum = 0.0;
        for (const Vector3& direction : directions_)
        {
            const double gain = directivity_.gain(frequency, direction);
            sum += gain * gain;
        }
        return sum / static_cast<double>(directions_.size());
    }

private:
    const Directivity& directivity_;
    std::vector<Vector3> directions_;
};
} // namespace grms
