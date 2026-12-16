// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// A meridian of the upper shell, drawn as a half ellipsoid (constants/handpan/body.hpp): from the top, (r, z) =
// (rim sin t, top cos t) for t from 0 to pi / 2, and the length along it, so that what lies on the shell is laid by
// the way along its surface (Simpson's rule, its error far below a micrometre at these steps).
#pragma once

#include <cmath>
#include <numbers>

#include "constants/handpan/body.hpp"
#include "kit/vector_math.hpp"
#include "models/vector3.hpp"

namespace grms::handpan
{
class ShellMeridian
{
public:
    static constexpr double RIM = DING_SHELL_DIAMETER / 2.0; // m
    static constexpr double TOP = HANG_HEIGHT / 2.0;         // m

    // the length from the top to `t` along the shell, m
    static double arc(double t)
    {
        const double h = t / STEPS;
        double sum = speed(0.0) + speed(t);
        for (int k = 1; k < STEPS; ++k)
            sum += (k % 2 == 1 ? 4.0 : 2.0) * speed(k * h);
        return sum * h / 3.0;
    }

    // from the top to the rim
    static double length() { return arc(std::numbers::pi / 2.0); }

    // the parameter `arc` metres from the top along the shell (the rim past its length)
    static double at(double length_from_top)
    {
        double low = 0.0, high = std::numbers::pi / 2.0;
        if (length_from_top <= 0.0)
            return 0.0;
        if (length_from_top >= arc(high))
            return high;
        for (int k = 0; k < BISECTIONS; ++k)
        {
            const double middle = 0.5 * (low + high);
            (arc(middle) < length_from_top ? low : high) = middle;
        }
        return 0.5 * (low + high);
    }

    static double radius(double t) { return RIM * std::sin(t); }
    static double height(double t) { return TOP * std::cos(t); }

    // the point of the shell `way` metres from the top, at `azimuth` (radians from x toward y)
    static Vector3 point(double way, double azimuth)
    {
        const double t = at(way), r = radius(t);
        return {r * std::cos(azimuth), r * std::sin(azimuth), height(t)};
    }

    // how far from the top along the shell a point of the shell lies, m
    static double way_of(const Vector3& point)
    {
        return arc(std::atan2(std::hypot(point.x, point.y) / RIM, point.z / TOP));
    }

    // out of the shell at a point of it (the gradient of (r / rim)^2 + (z / top)^2)
    static Vector3 normal(const Vector3& point)
    {
        return VectorMath::unit({point.x / (RIM * RIM), point.y / (RIM * RIM), point.z / (TOP * TOP)});
    }

private:
    static constexpr int STEPS = 256;     // even
    static constexpr int BISECTIONS = 52; // the parameter to the last bit of a double

    // |d(r, z) / dt|
    static double speed(double t) { return std::hypot(RIM * std::cos(t), TOP * std::sin(t)); }
};
} // namespace grms::handpan
