// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// Where a stand installs (session/players/stand_installer.hpp; Anthony, 16/12/2026): a body of no one in particular
// from the survey's men and women taken together; a hand pan on the lap of a seated player, against their belly, on a
// stand at the height of the hips of a standing one; the next ones beside, the strong hand's side first, a gap apart
// rim to rim, facing the player; within reach, a hand pan across the room out of it; the stand follows its player; a
// player a file gave no place seated behind their first instrument.
#include <cmath>
#include <string>

#include "constants/catalogue.hpp"
#include "modules/players/average_body.hpp"
#include "scene/geometry/frame.hpp"
#include "session/players/stand_installer.hpp"
#include "session/project/project_file.hpp"
#include "support/hand_pan_bodies.hpp"
#include "support/test_report.hpp"

using namespace grms;

namespace
{
constexpr double CLOSE = 1e-9;

bool near(const Pose& a, const Pose& b)
{
    const double turn = std::remainder(a.yaw - b.yaw, 360.0);
    return std::fabs(a.position.x - b.position.x) < CLOSE && std::fabs(a.position.y - b.position.y) < CLOSE &&
           std::fabs(a.position.z - b.position.z) < CLOSE && std::fabs(turn) < CLOSE &&
           std::fabs(a.pitch - b.pitch) < CLOSE && std::fabs(a.roll - b.roll) < CLOSE;
}

double between(const Pose& a, const Pose& b)
{
    return std::hypot(a.position.x - b.position.x, a.position.y - b.position.y, a.position.z - b.position.z);
}

Player a_player(Posture posture, Handedness handedness)
{
    Player p;
    p.place = {{2.0, 1.0, 0.0}, 37.0};
    p.posture = posture;
    p.hands.handedness = handedness;
    return p;
}

// `pose` seen from `player`'s place
Vector3 seen(const Player& player, const Pose& pose) { return Frame(player.place).to_local(pose.position); }
} // namespace

int main()
{
    test::TestReport report("stand_installer");
    const InstrumentKind& pan = catalogue::HAND_PAN;
    const double radius = pan.installation.radius;

    const Measured mixed = AverageBody::of({10.0, 1.0, 8.0, 1.0});
    report.expect(std::fabs(mixed.value - 9.0 * 0.0254) < 1e-15 && std::fabs(mixed.spread - std::sqrt(2.0) / 9.0) < 1e-15,
                  "a dimension of men and women taken together: the mean of the medians, the mixture's spread");
    const double lap = StandInstaller::height(BodyPlace::lap), hips = StandInstaller::height(BodyPlace::before_hips);
    report.expect(lap > 0.55 && lap < 0.62 && hips > 0.84 && hips < 0.90,
                  "the lap " + std::to_string(lap) + " m and the hips " + std::to_string(hips) + " m above the floor");

    const Player seated = a_player(Posture::seated, Handedness::right_handed);
    const Installed first = StandInstaller::install(seated, pan, 0);
    const Vector3 ahead = seen(seated, first.pose);
    const double out = AverageBody::metres(body::ABDOMINAL_DEPTH) + radius;
    report.expect(first.on_body && std::fabs(ahead.x - out) < CLOSE && std::fabs(ahead.y) < CLOSE &&
                      std::fabs(ahead.z - lap) < CLOSE && std::fabs(first.pose.yaw - seated.place.yaw) < CLOSE,
                  "a seated player's hand pan on their lap, straight before them, its rim against their belly");
    const Player standing = a_player(Posture::standing, Handedness::right_handed);
    const Installed stood = StandInstaller::install(standing, pan, 0);
    report.expect(!stood.on_body && std::fabs(seen(standing, stood.pose).z - hips) < CLOSE,
                  "a standing player's hand pan on a stand at the height of their hips");

    const Installed second = StandInstaller::install(seated, pan, 1), third = StandInstaller::install(seated, pan, 2),
                    fourth = StandInstaller::install(seated, pan, 3);
    const double rim_to_rim = 2.0 * radius + body::STAND_GAP;
    report.expect(!second.on_body && seen(seated, second.pose).y < 0.0 && seen(seated, third.pose).y > 0.0 &&
                      std::fabs(seen(seated, second.pose).z - lap) < CLOSE,
                  "the next hand pans on stands at the same height, the right hand's side first, then the left's");
    report.expect(std::fabs(between(first.pose, second.pose) - rim_to_rim) < CLOSE &&
                      std::fabs(between(first.pose, third.pose) - rim_to_rim) < CLOSE &&
                      std::fabs(between(second.pose, fourth.pose) - rim_to_rim) < CLOSE,
                  "neighbours a gap apart, rim to rim");
    const Vector3 beside = seen(seated, second.pose);
    report.expect(std::fabs(std::remainder(second.pose.yaw - seated.place.yaw -
                                               std::atan2(beside.y, beside.x) / angles::RADIANS_PER_DEGREE,
                                           360.0)) < CLOSE,
                  "each facing the player");
    const Player lefty = a_player(Posture::seated, Handedness::left_handed);
    report.expect(seen(lefty, StandInstaller::install(lefty, pan, 1).pose).y > 0.0,
                  "a left-handed player's second hand pan on their left");

    Pose far = first.pose;
    far.position.x += 2.0 * std::cos(37.0 * angles::RADIANS_PER_DEGREE);
    far.position.y += 2.0 * std::sin(37.0 * angles::RADIANS_PER_DEGREE);
    report.expect(StandInstaller::reachable(seated, pan, first.pose) &&
                      StandInstaller::reachable(seated, pan, second.pose) &&
                      StandInstaller::reachable(seated, pan, third.pose) &&
                      StandInstaller::reachable(standing, pan, stood.pose) &&
                      !StandInstaller::reachable(seated, pan, far),
                  "the stand within the player's reach, a hand pan 2 m further out of it");

    Player moved = seated;
    moved.place = {{-1.5, 4.0, 0.0}, -120.0};
    report.expect(near(StandInstaller::follow(seated.place, moved.place, second.pose),
                       StandInstaller::install(moved, pan, 1).pose) &&
                      near(StandInstaller::place_for(pan, first.pose), seated.place),
                  "the stand follows its player; a player found behind their first instrument");

    const StudioProject unplaced = ProjectFile::read(
        "{\"format\": \"GRM Studio project\", \"version\": 1, \"project\": {\"room\": {\"size\": [8, 6, 2.8]},"
        " \"players\": [{}, {}], \"hand_pans\": [{\"notes\": [50], \"pose\": {\"position\": [4.5, 3.4, 0.8]}},"
        " {\"notes\": [50], \"pose\": {\"position\": [2, 1, 0.8], \"yaw\": 90}, \"player\": 1}]}}");
    report.expect(near(unplaced.players[1].place, StandInstaller::place_for(pan, unplaced.instruments[1].pose)) &&
                      std::fabs(unplaced.players[1].place.yaw - 90.0) < CLOSE &&
                      near(unplaced.players[0].place, StandInstaller::place_for(pan, unplaced.instruments[0].pose)),
                  "a player a file gave no place behind their first hand pan, facing the way it faces");
    return report.finish();
}
