// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// A meridian of the upper shell, drawn as a half ellipsoid (constants/handpan/body.hpp): from the top, (r, z) =
// (rim sin t, top cos t) for t from 0 to pi / 2, and the length along it, so that what lies on the shell is laid by
// the way along its surface (Simpson's rule on each cell of a table made once, its error far below a micrometre; a
// length turned back into its parameter by Newton's steps within one cell).
#pragma once

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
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

    // the length from the top to `t` along the shell, m: the table's cell below `t`, then Simpson's rule within it
    static double arc(double t)
    {
        const auto& lengths = table();
        const auto cell = static_cast<std::size_t>(std::clamp(t / CELL, 0.0, static_cast<double>(CELLS - 1)));
        return lengths[cell] + simpson(static_cast<double>(cell) * CELL, t);
    }

    // from the top to the rim
    static double length() { return table()[CELLS]; }

    // the parameter `arc` metres from the top along the shell (the rim past its length): the cell it falls in, then
    // Newton's steps (the arc's derivative is the speed along the meridian)
    static double at(double length_from_top)
    {
        const auto& lengths = table();
        if (length_from_top <= 0.0)
            return 0.0;
        if (length_from_top >= lengths[CELLS])
            return std::numbers::pi / 2.0;
        const auto cell = static_cast<std::size_t>(
            std::upper_bound(lengths.begin(), lengths.end(), length_from_top) - lengths.begin() - 1);
        const double low = static_cast<double>(cell) * CELL, high = low + CELL;
        double t = low + CELL * (length_from_top - lengths[cell]) / (lengths[cell + 1] - lengths[cell]);
        for (int k = 0; k < NEWTON_STEPS; ++k)
            t = std::clamp(t - (lengths[cell] + simpson(low, t) - length_from_top) / speed(t), low, high);
        return t;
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
    static constexpr std::size_t CELLS = 512;                                 // of the meridian, the table's
    static constexpr double CELL = std::numbers::pi / 2.0 / static_cast<double>(CELLS);
    static constexpr int STEPS = 8;        // even: Simpson's steps within a cell
    static constexpr int NEWTON_STEPS = 4; // from the cell's straight line to the last bit of a double

    // the length from the top to each cell's start, the rim's last; made once
    static const std::array<double, CELLS + 1>& table()
    {
        static const std::array<double, CELLS + 1> lengths = [] {
            std::array<double, CELLS + 1> made{};
            for (std::size_t c = 1; c <= CELLS; ++c)
                made[c] = made[c - 1] + simpson(static_cast<double>(c - 1) * CELL, static_cast<double>(c) * CELL);
            return made;
        }();
        return lengths;
    }

    // the length along the shell from `from` to `to`, within a cell
    static double simpson(double from, double to)
    {
        const double h = (to - from) / STEPS;
        double sum = speed(from) + speed(to);
        for (int k = 1; k < STEPS; ++k)
            sum += (k % 2 == 1 ? 4.0 : 2.0) * speed(from + k * h);
        return sum * h / 3.0;
    }

    // |d(r, z) / dt|
    static double speed(double t) { return std::hypot(RIM * std::cos(t), TOP * std::sin(t)); }
};
} // namespace grms::handpan
