// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// From the room to what stands in it, and back (models/pose.hpp): R = Rz(yaw) Ry(-pitch) Rx(roll) turns the local axes
// into the room's; a room point p is seen locally at R^T (p - position), a room direction d at R^T d.
#pragma once

#include <array>
#include <cmath>

#include "models/pose.hpp"
#include "models/vector3.hpp"
#include "scene/geometry/spherical.hpp"

namespace grms
{
class Frame
{
public:
    explicit Frame(const Pose& pose) : origin_(pose.position)
    {
        const double y = pose.yaw * spherical::RADIANS_PER_DEGREE;
        const double p = -pose.pitch * spherical::RADIANS_PER_DEGREE; // about y, raising the front is negative
        const double r = pose.roll * spherical::RADIANS_PER_DEGREE;
        const double cy = std::cos(y), sy = std::sin(y), cp = std::cos(p), sp = std::sin(p), cr = std::cos(r),
                     sr = std::sin(r);
        // columns: the local x, y and z axes in the room
        rows_ = {{{cy * cp, cy * sp * sr - sy * cr, cy * sp * cr + sy * sr},
                  {sy * cp, sy * sp * sr + cy * cr, sy * sp * cr - cy * sr},
                  {-sp, cp * sr, cp * cr}}};
    }

    // a room point, in local axes
    Vector3 to_local(const Vector3& point) const
    {
        return turned_to_local({point.x - origin_.x, point.y - origin_.y, point.z - origin_.z});
    }

    // a direction of the room, in local axes (turned, not moved)
    Vector3 turned_to_local(const Vector3& d) const
    {
        return {rows_[0][0] * d.x + rows_[1][0] * d.y + rows_[2][0] * d.z,
                rows_[0][1] * d.x + rows_[1][1] * d.y + rows_[2][1] * d.z,
                rows_[0][2] * d.x + rows_[1][2] * d.y + rows_[2][2] * d.z};
    }

    // a local point, in the room
    Vector3 to_room(const Vector3& local) const
    {
        return {origin_.x + rows_[0][0] * local.x + rows_[0][1] * local.y + rows_[0][2] * local.z,
                origin_.y + rows_[1][0] * local.x + rows_[1][1] * local.y + rows_[1][2] * local.z,
                origin_.z + rows_[2][0] * local.x + rows_[2][1] * local.y + rows_[2][2] * local.z};
    }

private:
    Vector3 origin_;
    std::array<std::array<double, 3>, 3> rows_{};
};
} // namespace grms
