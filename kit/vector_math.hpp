// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// The arithmetic of room vectors (models/vector3.hpp): sums, scaling, dot and cross products, length, direction, a
// component by its axis.
#pragma once

#include <cmath>
#include <cstddef>

#include "models/vector3.hpp"

namespace grms
{
class VectorMath
{
public:
    static Vector3 add(const Vector3& a, const Vector3& b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
    static Vector3 subtract(const Vector3& a, const Vector3& b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
    static Vector3 scale(const Vector3& v, double k) { return {v.x * k, v.y * k, v.z * k}; }
    static double dot(const Vector3& a, const Vector3& b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
    static Vector3 cross(const Vector3& a, const Vector3& b)
    {
        return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x};
    }
    static double length(const Vector3& v) { return std::sqrt(dot(v, v)); }

    // the component along `axis` (0: x, 1: y, 2: z)
    static double& component(Vector3& v, std::size_t axis) { return axis == 0 ? v.x : axis == 1 ? v.y : v.z; }
    static double component(const Vector3& v, std::size_t axis) { return axis == 0 ? v.x : axis == 1 ? v.y : v.z; }

    // `v` scaled to a length of 1 (the zero vector stays zero)
    static Vector3 unit(const Vector3& v)
    {
        const double l = length(v);
        return l > 0.0 ? scale(v, 1.0 / l) : Vector3{};
    }
};
} // namespace grms
