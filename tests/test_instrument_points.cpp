// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// An instrument's points carried into the room (scene/instrument_points.hpp, scene/geometry/frame.hpp): a pose given
// in local axes turns as the frame and the local pose do one after the other, even pitched straight up; each point
// keeps its place and its facing on the instrument however the instrument stands, and its directivity; a listener sees
// each point from where the instrument's own axes say.
#include <cmath>
#include <cstddef>
#include <memory>
#include <span>
#include <vector>

#include "models/instrument_placement.hpp"
#include "models/pose.hpp"
#include "models/source_placement.hpp"
#include "scene/geometry/frame.hpp"
#include "scene/instrument_points.hpp"
#include "scene/sources/omnidirectional.hpp"
#include "support/test_report.hpp"

using namespace grms;

namespace
{
constexpr double TOLERANCE = 1e-12;

bool same(const Vector3& a, const Vector3& b)
{
    return std::fabs(a.x - b.x) < TOLERANCE && std::fabs(a.y - b.y) < TOLERANCE && std::fabs(a.z - b.z) < TOLERANCE;
}

// the composed pose moves points as the frame after the local pose does
bool composes(const Pose& outer, const Pose& local)
{
    const Frame frame(outer), composed(frame.to_room(local)), inner(local);
    const Vector3 points[] = {{}, {1.0, 0.0, 0.0}, {0.0, 1.0, 0.0}, {0.0, 0.0, 1.0}, {-0.4, 0.7, 1.3}};
    for (const Vector3& p : points)
        if (!same(composed.to_room(p), frame.to_room(inner.to_room(p))))
            return false;
    return true;
}

bool same_angle(double a, double b)
{
    return std::fabs(std::remainder(a - b, 360.0)) < 1e-9;
}

double distance(const Vector3& a, const Vector3& b)
{
    return std::hypot(a.x - b.x, a.y - b.y, a.z - b.z);
}
} // namespace

int main()
{
    test::TestReport report("instrument_points");

    const Pose outers[] = {{}, {{1.5, -2.0, 0.3}, 37.0, -12.0, 8.0}, {{0.2, 0.4, 1.0}, -150.0, 70.0, -95.0}};
    const Pose locals[] = {{}, {{0.3, 0.0, 0.0}, 90.0}, {{-0.2, 0.25, -0.1}, 12.0, 33.0, 140.0}, {{}, 0.0, 90.0, 0.0},
                           {{0.1, 0.0, 0.0}, 25.0, -90.0, 40.0}};
    bool composed = true;
    for (const Pose& outer : outers)
        for (const Pose& local : locals)
            composed = composed && composes(outer, local);
    report.expect(composed, "a local pose in the room turns as the frame after the local pose, pitched up or down too");
    report.expect(composes({{}, 0.0, 60.0, 0.0}, {{}, 0.0, 30.0, 0.0}),
                  "two pitches that add up to 90 degrees, yaw and roll then told apart no more");

    const auto omni = std::make_shared<const Omnidirectional>();
    const SourcePlacement front{{{0.3, 0.0, 0.0}}, omni}, left{{{0.0, 0.3, 0.0}, 90.0}, omni},
        below{{{0.0, 0.0, -0.1}, 0.0, -90.0, 0.0}, omni};
    InstrumentPlacement instrument{{{2.0, 1.0, 0.8}, 90.0}, {front, left, below}};
    const std::vector<SourcePlacement> placed = InstrumentPoints::in_room(std::span(&instrument, 1));
    report.expect(placed.size() == 3, "each point a source");
    report.expect(same(placed[0].pose.position, {2.0, 1.3, 0.8}) && same_angle(placed[0].pose.yaw, 90.0),
                  "the instrument facing the left: its front point on its left in the room, facing the left");
    report.expect(same(placed[1].pose.position, {1.7, 1.0, 0.8}) && same_angle(placed[1].pose.yaw, 180.0),
                  "its left point behind it, facing back");
    report.expect(placed[0].directivity == omni && placed[2].directivity == omni, "each point keeps its directivity");

    const Vector3 listener{4.0, 2.5, 1.2};
    bool held = true;
    for (double yaw = 0.0; yaw < 360.0; yaw += 30.0)
    {
        instrument.pose = {{2.0, 1.0, 0.8}, yaw, 15.0, -10.0};
        std::vector<SourcePlacement> turned;
        InstrumentPoints::place(instrument, turned);
        const Frame body(instrument.pose);
        for (std::size_t i = 0; i < turned.size(); ++i)
        {
            const SourcePlacement& local = instrument.points[i];
            // where the point is and how it faces, seen from the instrument, and the listener seen from the point
            held = held && same(body.to_local(turned[i].pose.position), local.pose.position) &&
                   std::fabs(distance(turned[i].pose.position, instrument.pose.position) -
                             distance(local.pose.position, {})) < TOLERANCE &&
                   same(Frame(turned[i].pose).to_local(listener), Frame(local.pose).to_local(body.to_local(listener)));
        }
    }
    report.expect(held, "turning the instrument turns every point with it: place, facing, the listener as each point sees them");
    return report.finish();
}
