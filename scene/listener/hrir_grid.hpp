// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// The directions a head was measured from, to find the one nearest any direction: the largest cosine between the
// direction asked and a measured one, over every measured direction. Built once with the set; a search reads only.
#pragma once

#include <cstddef>
#include <vector>

#include "models/hrir_set.hpp"
#include "models/spherical_position.hpp"
#include "models/vector3.hpp"
#include "scene/geometry/spherical.hpp"

namespace grms
{
class HrirGrid
{
public:
    explicit HrirGrid(const HrirSet& set)
    {
        directions_.reserve(set.positions.size());
        for (const SphericalPosition& position : set.positions)
            directions_.push_back(spherical::direction_of(position));
    }

    // the measured position nearest `direction` (a unit vector in the listener's axes)
    std::size_t nearest(const Vector3& direction) const
    {
        std::size_t best = 0;
        double best_cosine = -2.0;
        for (std::size_t i = 0; i < directions_.size(); ++i)
        {
            const Vector3& d = directions_[i];
            const double cosine = d.x * direction.x + d.y * direction.y + d.z * direction.z;
            if (cosine > best_cosine)
            {
                best_cosine = cosine;
                best = i;
            }
        }
        return best;
    }

    std::size_t nearest(const SphericalPosition& position) const { return nearest(spherical::direction_of(position)); }

    const Vector3& direction(std::size_t position) const { return directions_[position]; }
    std::size_t size() const { return directions_.size(); }

private:
    std::vector<Vector3> directions_;
};
} // namespace grms
