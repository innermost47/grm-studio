// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// The axes of what stands in the room: yaw turns to the left, pitch raises the front, roll lowers the right ear; a
// point goes to local axes and back; positions around the head go to vectors and back.
#include <cmath>
#include <numbers>
#include <string>

#include "models/pose.hpp"
#include "scene/geometry/frame.hpp"
#include "scene/geometry/spherical.hpp"
#include "support/test_report.hpp"

using namespace grms;

namespace
{
bool same(const Vector3& a, const Vector3& b, double tolerance = 1e-12)
{
    return std::fabs(a.x - b.x) < tolerance && std::fabs(a.y - b.y) < tolerance && std::fabs(a.z - b.z) < tolerance;
}
} // namespace

int main()
{
    test::TestReport report("frame");
    const Vector3 ahead{1.0, 0.0, 0.0}, left{0.0, 1.0, 0.0};

    report.expect(same(Frame({{}, 90.0, 0.0, 0.0}).to_room(ahead), {0.0, 1.0, 0.0}), "a yaw of 90 faces the left");
    report.expect(same(Frame({{}, 0.0, 30.0, 0.0}).to_room(ahead), {std::cos(std::numbers::pi / 6.0), 0.0, std::sin(std::numbers::pi / 6.0)}),
                  "a pitch of 30 raises the front by 30 degrees");
    report.expect(same(Frame({{}, 0.0, 0.0, 90.0}).to_room(left), {0.0, 0.0, 1.0}),
                  "a roll of 90 toward the right shoulder lifts the left ear up");
    report.expect(same(Frame({{}, 90.0, 0.0, 0.0}).to_local({1.0, 0.0, 0.0}), {0.0, -1.0, 0.0}),
                  "facing the left, what was ahead is on the right");

    const Frame posed({{1.5, -2.0, 0.3}, 37.0, -12.0, 8.0});
    const Vector3 p{-0.7, 2.2, 1.9};
    report.expect(same(posed.to_room(posed.to_local(p)), p), "a point goes to local axes and back");
    report.expect(same(posed.to_local({1.5, -2.0, 0.3}), {}), "the pose's own position is its origin");

    bool round_trip = true;
    for (double azimuth = 0.0; azimuth < 360.0; azimuth += 17.0)
        for (double elevation = -80.0; elevation <= 80.0; elevation += 20.0)
        {
            const SphericalPosition back =
                spherical::position_of(spherical::direction_of({azimuth, elevation, 1.0}));
            round_trip = round_trip && std::fabs(back.azimuth - azimuth) < 1e-9 &&
                         std::fabs(back.elevation - elevation) < 1e-9 && std::fabs(back.distance - 1.0) < 1e-12;
        }
    report.expect(round_trip, "a position around the head goes to a direction and back");
    return report.finish();
}
