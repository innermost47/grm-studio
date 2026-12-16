// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// The pinhole the room is seen through (app/room/room_camera.hpp): straight ahead is drawn on the lifted horizon, the
// left on the left, what is higher higher, nearer things larger; a point of the floor drawn and read back is the same
// point, whichever way the head turns; a segment through the eyes' plane is cut, one behind them not drawn. The head's
// dial (app/room/head_dial.hpp): pointing up faces the room's x axis, right turns the head right; a head drawn facing
// a way and read back from a pointer drawn there has the same yaw. A flat polygon round the eyes is drawn cut at them.
#include <cmath>

#include "app/room/head_dial.hpp"
#include "app/room/room_camera.hpp"
#include "constants/angles.hpp"
#include "constants/ui/room_view.hpp"
#include "models/pose.hpp"
#include "support/test_report.hpp"

using namespace grms;
using namespace grms::ui;

int main()
{
    test::TestReport report("room_camera");
    const juce::Rectangle<float> bounds(0.0f, 0.0f, 1000.0f, 600.0f);
    const float horizon = static_cast<float>(room_view::HORIZON) * 600.0f;

    const RoomCamera facing_x({{0.0, 0.0, 1.2}}, bounds);
    const auto ahead = facing_x.project({5.0, 0.0, 1.2});
    report.expect(ahead && std::fabs(ahead->x - 500.0f) < 1e-3f && std::fabs(ahead->y - horizon) < 1e-3f,
                  "straight ahead at eye height: the middle, on the horizon");
    const auto left = facing_x.project({5.0, 1.0, 1.2}), high = facing_x.project({5.0, 0.0, 2.2});
    report.expect(left && left->x < 500.0f && high && high->y < horizon, "the left drawn left, the higher higher");
    report.expect(facing_x.scale_at({2.0, 0.0, 0.0}) > facing_x.scale_at({4.0, 0.0, 0.0}) &&
                      std::fabs(facing_x.scale_at({2.0, 0.0, 0.0}) - 2.0f * facing_x.scale_at({4.0, 0.0, 0.0})) <
                          1e-3f,
                  "twice as near, twice as large");
    report.expect(!facing_x.project({-1.0, 0.0, 1.2}), "behind the eyes: not drawn");

    bool round_trip = true;
    for (const double yaw : {0.0, 37.0, 180.0, -120.0})
    {
        const RoomCamera turned({{3.0, 2.0, 1.2}, yaw}, bounds);
        for (const float x : {100.0f, 500.0f, 900.0f})
            for (const float y : {300.0f, 450.0f, 590.0f})
            {
                const auto floor = turned.on_plane({x, y}, 0.0);
                const auto back = floor ? turned.project(*floor) : std::nullopt;
                round_trip = round_trip && back && std::fabs(back->x - x) < 1e-2f && std::fabs(back->y - y) < 1e-2f;
            }
    }
    report.expect(round_trip, "a point of the floor read back is the one drawn, whichever way the head turns");
    report.expect(!facing_x.on_plane({500.0f, 100.0f}, 0.0), "above the horizon there is no floor");

    const auto cut = facing_x.project({-2.0, 0.5, 0.0}, {4.0, 0.5, 0.0});
    report.expect(cut.has_value() && !facing_x.project({-2.0, 0.0, 0.0}, {-1.0, 0.0, 0.0}),
                  "a segment through the eyes' plane cut, one behind them not drawn");

    report.expect(std::fabs(HeadDial::yaw_toward({0.0f, -10.0f})) < 1e-9 &&
                      std::fabs(HeadDial::yaw_toward({10.0f, 0.0f}) + 90.0) < 1e-9 &&
                      std::fabs(HeadDial::yaw_toward({-10.0f, 0.0f}) - 90.0) < 1e-9,
                  "the dial: up faces the room's x axis, right turns the head right (-90), left left (+90)");
    bool dial_round_trip = true;
    for (double yaw = -175.0; yaw < 180.0; yaw += 25.0)
    {
        const float a = HeadDial::facing(yaw); // clockwise from the top: x = sin a, y = -cos a on screen
        const double back = HeadDial::yaw_toward({30.0f * std::sin(a), -30.0f * std::cos(a)});
        dial_round_trip = dial_round_trip && std::fabs(std::remainder(back - yaw, 360.0)) < 1e-4;
    }
    report.expect(dial_round_trip, "the dial: the yaw read where a head is drawn facing is that head's");

    // a floor round the eyes, seen from inside: the part ahead drawn (below the horizon), none of it above
    const RoomCamera inside({{4.0, 3.0, 1.2}, 30.0}, bounds);
    const juce::Path floor = inside.polygon({{0.0, 0.0, 0.0}, {8.0, 0.0, 0.0}, {8.0, 6.0, 0.0}, {0.0, 6.0, 0.0}});
    const auto below = inside.project({6.0, 4.0, 0.0});
    report.expect(below && floor.contains(*below) && !floor.contains({500.0f, horizon - 10.0f}),
                  "a floor round the eyes: drawn where it is seen, cut at the eyes, nothing above the horizon");
    report.expect(inside.polygon({{2.0, 2.0, 0.0}, {3.0, 2.0, 0.0}, {3.0, 3.0, 0.0}}).isEmpty(),
                  "a polygon all behind the eyes: nothing drawn");

    // eyes raised and looking down on a place from outside: what is straight ahead drawn at the centre, the floor
    // read back where it is drawn, nearer things lower on the screen
    const Pose above{{-6.0, 3.0, 6.0}, 0.0, -35.0};
    const RoomCamera looking_down(above, bounds, 50.0, 0.5);
    const double down = 35.0 * angles::RADIANS_PER_DEGREE;
    const Vector3 straight{-6.0 + 5.0 * std::cos(down), 3.0, 6.0 - 5.0 * std::sin(down)};
    const auto centred = looking_down.project(straight);
    bool floor_round_trip = true;
    for (const Vector3 p : {Vector3{1.0, 1.0, 0.0}, Vector3{6.0, 5.0, 0.0}, Vector3{3.0, 3.0, 0.0}})
    {
        const auto drawn = looking_down.project(p);
        const auto back = drawn ? looking_down.on_plane(*drawn, 0.0) : std::nullopt;
        floor_round_trip =
            floor_round_trip && back && std::fabs(back->x - p.x) < 1e-3 && std::fabs(back->y - p.y) < 1e-3;
    }
    const auto near_floor = looking_down.project({0.0, 3.0, 0.0});
    const auto far_floor = looking_down.project({8.0, 3.0, 0.0});
    report.expect(centred && std::fabs(centred->x - bounds.getCentreX()) < 1e-3f &&
                      std::fabs(centred->y - bounds.getCentreY()) < 1e-3f && floor_round_trip && near_floor &&
                      far_floor && near_floor->y > far_floor->y,
                  "eyes looking down from outside: straight ahead at the centre, the floor read back, nearer lower");
    return report.finish();
}
