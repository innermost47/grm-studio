// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// The convex hull of points of the screen (Andrew's monotone chain). A frustum of a cone is the convex hull of its two
// end circles, and a projection keeps that: the hull of the two circles as drawn is the frustum as drawn, exactly
// (app/room/didgeridoo_figure.hpp).
#pragma once

#include <algorithm>
#include <cstddef>
#include <vector>

#include <juce_graphics/juce_graphics.h>

namespace grms::ui
{
class ConvexHull
{
public:
    // the hull of `points`, a closed path (empty below three points)
    static juce::Path of(std::vector<juce::Point<float>> points)
    {
        const std::vector<juce::Point<float>> hull = corners(std::move(points));
        juce::Path path;
        if (hull.empty())
            return path;
        path.startNewSubPath(hull[0]);
        for (std::size_t i = 1; i < hull.size(); ++i)
            path.lineTo(hull[i]);
        path.closeSubPath();
        return path;
    }

    // the hull's corners in order, counterclockwise (none below three points)
    static std::vector<juce::Point<float>> corners(std::vector<juce::Point<float>> points)
    {
        if (points.size() < 3)
            return {};
        std::sort(points.begin(), points.end(), [](const auto& a, const auto& b) {
            return a.x < b.x || (a.x == b.x && a.y < b.y);
        });
        std::vector<juce::Point<float>> hull(2 * points.size());
        std::size_t k = 0;
        for (std::size_t i = 0; i < points.size(); ++i) // lower chain
        {
            while (k >= 2 && turn(hull[k - 2], hull[k - 1], points[i]) <= 0.0f)
                --k;
            hull[k++] = points[i];
        }
        for (std::size_t i = points.size() - 1, lower = k + 1; i-- > 0;) // upper chain
        {
            while (k >= lower && turn(hull[k - 2], hull[k - 1], points[i]) <= 0.0f)
                --k;
            hull[k++] = points[i];
        }
        hull.resize(k - 1); // the last corner is the first again
        return hull;
    }

private:
    // twice the signed area of the triangle a, b, c: positive when it turns one way, negative the other
    static float turn(juce::Point<float> a, juce::Point<float> b, juce::Point<float> c)
    {
        return (b.x - a.x) * (c.y - a.y) - (b.y - a.y) * (c.x - a.x);
    }
};
} // namespace grms::ui
