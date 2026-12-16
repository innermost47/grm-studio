// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// The hand pan roll in numbers (app/roll/, without JUCE): the D Kurd's fields alternate right and left as the scale
// rises (mirrored for a left-hander), smaller outwards; a line's height read back to its step; the ding lifted above
// the outer fields; a hit's circle inside its field wherever on it it is drawn, its place read back; a hit put near a sweet
// spot lands on it; a bar on screen; a touchpad's swipe asks for one bar, its inertia none, a new swipe another.
#include <cmath>
#include <vector>

#include "app/roll/roll_geometry.hpp"
#include "app/roll/wheel_gestures.hpp"
#include "constants/handpan/scales.hpp"
#include "support/test_report.hpp"

using namespace grms;
using namespace grms::ui;

int main()
{
    test::TestReport report("roll_geometry");
    const std::vector<int> kurd(handpan::D_KURD.begin(), handpan::D_KURD.end());
    const std::vector<int> right = RollLayout::columns(kurd, Handedness::right_handed);
    const std::vector<int> left = RollLayout::columns(kurd, Handedness::left_handed);
    report.expect(right == std::vector<int>{0, 1, -1, 2, -2, 3, -3, 4, -4}, "the ding in the middle, the scale alternating");
    bool mirrored = true;
    for (std::size_t i = 0; i < right.size(); ++i)
        mirrored = mirrored && left[i] == -right[i];
    report.expect(mirrored && RollLayout::reach(right) == 4, "mirrored for a left-hander; four columns a side");
    report.expect(RollLayout::circle_scale(4) < RollLayout::circle_scale(1), "smaller outwards");

    const RollGeometry geo(900.0, 640.0, 16, 4, 16.0);
    bool inverse = true;
    for (int step = 16; step < 32; ++step)
        inverse = inverse && geo.step_at(geo.row_y(step)) == step;
    report.expect(inverse, "a line's height read back to its step");
    report.expect(geo.centre(20, 0).y < geo.centre(20, 4).y, "the ding lifted above the outer fields");
    const StepRange range = geo.visible(64);
    report.expect(range.first == 16 && range.last == 31 && geo.visible(20).last == 19, "a bar on screen, within the pattern");

    bool inside = true, back = true;
    for (const double x : {-1.0, -0.3, 0.0, 0.7, 1.0})
        for (const double size : {0.0, 0.5, 1.0})
        {
            const double y = -0.7 * x; // a place within the disc, as a click on the field gives
            const RollPoint c = geo.hit_centre(20, 2, x * 0.7, y, size);
            const RollPoint f = geo.centre(20, 2);
            inside = inside && std::hypot(c.x - f.x, c.y - f.y) + geo.hit_radius(2, size) <= geo.radius(2) * (1.0 + 1e-9);
            const RollPoint place = geo.place_on_field(20, 2, c, size);
            back = back && std::fabs(place.x - 0.7 * x) < 1e-9 && std::fabs(place.y - y) < 1e-9;
        }
    report.expect(inside && back, "a hit's circle inside its field, its place read back");

    const TouchPoint o = handpan::FieldShapes::octave_antinode();
    const RollPoint near_o = RollGeometry::room_place({o.x + 0.03, o.y}, 0.5);
    const RollPoint snapped = RollGeometry::snapped(near_o, 0.5);
    const TouchPoint landed = handpan::HitPlace::field_place(snapped.x, snapped.y, 0.5);
    const RollPoint away = RollGeometry::snapped({0.5, 0.5}, 0.5);
    report.expect(std::fabs(landed.x - o.x) < 1e-12 && std::fabs(landed.y) < 1e-12 && away.x == 0.5 && away.y == 0.5,
                  "near the octave's sweet spot: on it; away from them: where drawn");

    WheelGestures wheel;
    int bars = 0;
    double t = 0.0;
    for (const double d : {0.01, 0.03, 0.05, 0.04, 0.02, 0.01, 0.005, 0.003})
        bars += wheel.feed(-d, t += 10.0);
    const int first = bars;
    for (const double d : {0.02, 0.05})
        bars += wheel.feed(-d, t += 10.0);
    report.expect(first == -1 && bars == -2, "a swipe and its inertia: one bar; a new swipe: another");
    report.expect(wheel.feed(0.05, t += 200.0) == 1, "after a pause, the other way: a bar back");
    return report.finish();
}
