// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// From the room to what stands in it, and back (models/pose.hpp): R = Rz(yaw) Ry(-pitch) Rx(roll) turns the local axes
// into the room's; a room point p is seen locally at R^T (p - position), a room direction d at R^T d. A pose given in
// local axes (a point of an instrument, in the instrument's own axes) is a pose of the room too: R R_local.
#pragma once

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>

#include "constants/angles.hpp"
#include "models/pose.hpp"
#include "models/vector3.hpp"
#include "scene/geometry/spherical.hpp"

namespace grms
{
class Frame
{
public:
    explicit Frame(const Pose& pose) : origin_(pose.position), rows_(rotation(pose)) {}

    // a pose given in local axes, in the room: its position moved, its axes turned with the frame's. At a pitch of
    // +-90 degrees yaw and roll turn about the same axis: the roll is then 0 and the yaw holds the whole turn
    Pose to_room(const Pose& local) const
    {
        const Rotation turn = rotation(local);
        Rotation r{};
        for (std::size_t i = 0; i < 3; ++i)
            for (std::size_t j = 0; j < 3; ++j)
                r[i][j] = rows_[i][0] * turn[0][j] + rows_[i][1] * turn[1][j] + rows_[i][2] * turn[2][j];
        const double sin_pitch = std::clamp(r[2][0], -1.0, 1.0); // r[2][0] = -sin(-pitch)
        const double pitch = std::asin(sin_pitch);
        const bool locked = std::fabs(sin_pitch) >= 1.0 - GIMBAL_LOCK;
        const double yaw = locked ? std::atan2(-r[0][1], r[1][1]) : std::atan2(r[1][0], r[0][0]);
        const double roll = locked ? 0.0 : std::atan2(r[2][1], r[2][2]);
        return {to_room(local.position), yaw / angles::RADIANS_PER_DEGREE, pitch / angles::RADIANS_PER_DEGREE,
                roll / angles::RADIANS_PER_DEGREE};
    }

    // a local point, in the room
    Vector3 to_room(const Vector3& local) const
    {
        return {origin_.x + rows_[0][0] * local.x + rows_[0][1] * local.y + rows_[0][2] * local.z,
                origin_.y + rows_[1][0] * local.x + rows_[1][1] * local.y + rows_[1][2] * local.z,
                origin_.z + rows_[2][0] * local.x + rows_[2][1] * local.y + rows_[2][2] * local.z};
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

private:
    using Rotation = std::array<std::array<double, 3>, 3>;

    // |sin pitch| this close to 1: yaw and roll no longer told apart (cos pitch about 1.4e-6)
    static constexpr double GIMBAL_LOCK = 1e-12;

    // the pose's local axes in the room, as columns
    static Rotation rotation(const Pose& pose)
    {
        const double y = pose.yaw * angles::RADIANS_PER_DEGREE;
        const double p = -pose.pitch * angles::RADIANS_PER_DEGREE; // about y, raising the front is negative
        const double r = pose.roll * angles::RADIANS_PER_DEGREE;
        const double cy = std::cos(y), sy = std::sin(y), cp = std::cos(p), sp = std::sin(p), cr = std::cos(r),
                     sr = std::sin(r);
        return {{{cy * cp, cy * sp * sr - sy * cr, cy * sp * cr + sy * sr},
                 {sy * cp, sy * sp * sr + cy * cr, sy * sp * cr - cy * sr},
                 {-sp, cp * sr, cp * cr}}};
    }

    Vector3 origin_;
    Rotation rows_;
};
} // namespace grms
