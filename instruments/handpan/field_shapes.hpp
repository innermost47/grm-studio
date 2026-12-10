// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// How each mode of a tone field moves from place to place: the shapes of a clamped plate [L69], each scaled to 1 at its
// antinode (constants/handpan/touch.hpp). (0,1) the fundamental, highest at the apex 'D'; (1,1)a the octave, one nodal
// line across the short way, its antinodes 'O' on the long axis; (1,1)b the compound fifth, its antinodes 'P' on the
// short axis; (2,1)a and (2,1)b two nodal diameters, on the axes and between them. A place off the field moves nothing.
#pragma once

#include <array>
#include <cmath>
#include <cstddef>
#include <numbers>

#include "constants/handpan/sound.hpp"
#include "constants/handpan/touch.hpp"
#include "models/touch_point.hpp"

namespace grms::handpan
{
class FieldShapes
{
public:
    using Shapes = std::array<double, FIELD_MODE_COUNT>;

    // mode `mode`'s displacement at `point`, against its antinode's (-1..1)
    static double of_mode(std::size_t mode, TouchPoint point)
    {
        const double r2 = point.x * point.x + point.y * point.y;
        if (r2 >= 1.0)
            return 0.0;
        const double clamp = (1.0 - r2) * (1.0 - r2); // the rim holds the plate: no motion, no slope
        switch (mode)
        {
        case 0:
            return clamp;
        case 1:
            return point.x * clamp / ONE_DIAMETER_PEAK;
        case 2:
            return point.y * clamp / ONE_DIAMETER_PEAK;
        case 3:
            return (point.x * point.x - point.y * point.y) * clamp / TWO_DIAMETERS_PEAK;
        default:
            return 2.0 * point.x * point.y * clamp / TWO_DIAMETERS_PEAK;
        }
    }

    // every mode's displacement at `point`
    static Shapes at(TouchPoint point)
    {
        Shapes shapes{};
        for (std::size_t m = 0; m < shapes.size(); ++m)
            shapes[m] = of_mode(m, point);
        return shapes;
    }

    // the share of the field's mass a mode moves as a whole: the mean of its shape squared over the field (its modal
    // mass over the plate's mass, the shape 1 at its antinode)
    static double mass_share(std::size_t mode)
    {
        return mean_over_field(mode, [](double shape) { return shape * shape; });
    }

    // the share of the field's area a mode moves air with: the mean of its shape's magnitude over the field (a piston
    // of the whole field moves 1; the clamped fundamental a third)
    static double volume_share(std::size_t mode)
    {
        return mean_over_field(mode, [](double shape) { return std::fabs(shape); });
    }

    static const Shapes& volume_shares()
    {
        static const Shapes shares = [] {
            Shapes s{};
            for (std::size_t m = 0; m < s.size(); ++m)
                s[m] = volume_share(m);
            return s;
        }();
        return shares;
    }

    // every mode's share, computed once
    static const Shapes& mass_shares()
    {
        static const Shapes shares = [] {
            Shapes s{};
            for (std::size_t m = 0; m < s.size(); ++m)
                s[m] = mass_share(m);
            return s;
        }();
        return shares;
    }

    // where the octave's antinode lies on the long axis ('O'), the compound fifth's on the short one ('P')
    static TouchPoint octave_antinode() { return {ONE_DIAMETER_RADIUS, 0.0}; }
    static TouchPoint fifth_antinode() { return {0.0, ONE_DIAMETER_RADIUS}; }

private:
    // the mean of `of(shape)` over the field, in rings and sectors (constants/handpan/touch.hpp)
    template <class Of>
    static double mean_over_field(std::size_t mode, const Of& of)
    {
        double sum = 0.0, area = 0.0;
        for (int i = 0; i < MASS_SHARE_RINGS; ++i)
        {
            const double r = (i + 0.5) / MASS_SHARE_RINGS;
            for (int j = 0; j < MASS_SHARE_SECTORS; ++j)
            {
                const double theta = 2.0 * std::numbers::pi * (j + 0.5) / MASS_SHARE_SECTORS;
                sum += of(of_mode(mode, {r * std::cos(theta), r * std::sin(theta)})) * r;
                area += r;
            }
        }
        return sum / area;
    }
};
} // namespace grms::handpan
