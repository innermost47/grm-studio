// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// Who plays, changed on what is composed (session/players/stand_editor.hpp; Anthony, 16/12/2026): a hand pan added to
// a player's stand, installed beside the first, named after the others; refused, saying which demand, to a body whose
// hands a guitar holds; taken away, every card forgetting it; given to another player, installed in their stand; a
// player added beside the last (on their left, else their right, else the middle of the room); taken away with their
// instruments, never the last one; moved, their stand following; standing, their stand installed again; raised
// alone or with the whole stand, only where a human plays (the hands near the elbow); renamed. A didgeridoo beside a
// hand pan: at the lips, straight before the player (the first of its place), its bore down to the floor, a second
// refused (one pair of lips); standing, too short to reach the floor at its steepest: on its support, no hand on it;
// its bore made longer: off its support, down to the floor again.
#include <cmath>
#include <numbers>
#include <cstddef>
#include <optional>
#include <string>
#include <variant>
#include <vector>

#include "constants/body.hpp"
#include "constants/catalogue.hpp"
#include "constants/didgeridoo/player.hpp"
#include "constants/handpan/scales.hpp"
#include "constants/handpan/sound.hpp"
#include "models/composition.hpp"
#include "models/didgeridoo/didgeridoo_body.hpp"
#include "modules/instruments/instrument_bodies.hpp"
#include "modules/players/average_body.hpp"
#include "models/height_range.hpp"
#include "session/players/stand_editor.hpp"
#include "session/players/stand_installer.hpp"
#include "support/stand_kinds.hpp"
#include "support/hand_pan_bodies.hpp"
#include "support/test_report.hpp"

using namespace grms;

namespace
{
constexpr double CLOSE = 1e-9;
const Vector3 ROOM{8.0, 6.0, 2.8};

bool near(const Pose& a, const Pose& b)
{
    return std::fabs(a.position.x - b.position.x) < CLOSE && std::fabs(a.position.y - b.position.y) < CLOSE &&
           std::fabs(a.position.z - b.position.z) < CLOSE && std::fabs(std::remainder(a.yaw - b.yaw, 360.0)) < CLOSE;
}

// one player at (4, 3), facing +x, a hand pan on their lap, a card where it plays its part 0
Composition one_player()
{
    Composition c;
    Player player;
    player.name = "Player 1";
    player.place = {{4.0, 3.0, 0.0}, 0.0};
    c.players = {player};
    const std::vector<int> kurd(handpan::D_KURD.begin(), handpan::D_KURD.end());
    StandEditor::add(c, 0, test::hand_pan(kurd));
    test::pan(c.instruments[0]).parts = {{"Groove", {}}};
    Section card;
    card.variants = {{{0}}};
    c.conductor.sections = {card};
    return c;
}
} // namespace

int main()
{
    test::TestReport report("stand_editor");
    const std::vector<int> kurd(handpan::D_KURD.begin(), handpan::D_KURD.end());
    Composition c = one_player();
    report.expect(c.instruments.size() == 1 && c.instruments[0].name == "Hand pan 1" &&
                      test::pan(c.instruments[0]).settings.on_lap &&
                      near(c.instruments[0].pose, StandInstaller::install(c.players[0], catalogue::HAND_PAN, 0).pose),
                  "a hand pan added to a stand: on the seated player's lap, named");

    const std::optional<std::size_t> second = StandEditor::add(c, 0, test::hand_pan(kurd));
    report.expect(second == 1 && c.instruments[1].name == "Hand pan 2" &&
                      !test::pan(c.instruments[1]).settings.on_lap &&
                      c.instruments.size() == 2 && test::pan(c.instruments[1]).parts.empty() &&
                      near(c.instruments[1].pose, StandInstaller::install(c.players[0], catalogue::HAND_PAN, 1).pose),
                  "a second one beside the first, on a stand, no parts yet");

    const Admission guitar = StandEditor::admit(c, 0, test::stand_kinds::GUITAR);
    report.expect(guitar.refused == Admission::Refused::body && guitar.demand == 0 &&
                      StandEditor::admit(c, 0, catalogue::HAND_PAN).admitted(),
                  "a guitar refused to hands that strike hand pans, saying which demand; a third hand pan admitted");

    Composition crowded = c;
    std::size_t held = 2;
    while (StandEditor::admit(crowded, 0, catalogue::HAND_PAN).admitted() && held < 16)
    {
        StandEditor::add(crowded, 0, test::hand_pan({62, 69}));
        ++held;
    }
    report.expect(StandEditor::admit(crowded, 0, catalogue::HAND_PAN).refused == Admission::Refused::reach &&
                      held == 3 && held <= static_cast<std::size_t>(handpan::MAX_PANS_PER_PLAYER),
                  "three hand pans, before and on either side; a fourth would lie behind the shoulders, refused so");

    c.conductor.sections[0].variants = {{{0, 0}}};
    StandEditor::remove(c, 0);
    report.expect(c.instruments.size() == 1 && c.instruments[0].name == "Hand pan 2" &&
                      test::pan(c.instruments[0]).parts.empty() &&
                      c.conductor.sections[0].variants[0].parts == std::vector<int>{0},
                  "a hand pan taken away: its parts with it, every card forgetting it");
    StandEditor::add(c, 0, test::hand_pan(kurd));
    report.expect(c.instruments[1].name == "Hand pan 1", "a new one named with the first name free");

    const std::size_t newcomer = StandEditor::add_player(c, ROOM);
    report.expect(newcomer == 1 && c.players[1].name == "Player 2" &&
                      near(c.players[1].place, {{4.0, 3.0 + body::PLAYERS_APART, 0.0}, 0.0}),
                  "a player added on the last one's left, facing the same way");
    c.players[1].place = {{4.0, ROOM.y - 0.5, 0.0}, 0.0};
    const std::size_t third = StandEditor::add_player(c, ROOM);
    report.expect(near(c.players[third].place, {{4.0, ROOM.y - 0.5 - body::PLAYERS_APART, 0.0}, 0.0}),
                  "on their right when the wall is on their left");

    report.expect(StandEditor::give(c, 1, newcomer) && c.instruments[1].player == newcomer &&
                      test::pan(c.instruments[1]).settings.on_lap &&
                      near(c.instruments[1].pose,
                           StandInstaller::install(c.players[newcomer], catalogue::HAND_PAN, 0).pose),
                  "a hand pan given to another player: installed in their stand, on their lap");

    const Pose to{{2.0, 2.0, 0.0}, 90.0};
    const Pose expected = StandInstaller::follow(c.players[newcomer].place, to, c.instruments[1].pose);
    const Composition unmoved = c;
    StandEditor::move_player(c, newcomer, to);
    report.expect(near(c.players[newcomer].place, to) && near(c.instruments[1].pose, expected) &&
                      StandEditor::only_moved(unmoved, c),
                  "a player moved, their stand following: only moved");

    StandEditor::set_posture(c, newcomer, Posture::standing);
    report.expect(!test::pan(c.instruments[1]).settings.on_lap &&
                      std::fabs(c.instruments[1].pose.position.z - StandInstaller::height(BodyPlace::before_hips)) <
                          CLOSE,
                  "a player standing: their hand pan on a stand at the height of their hips");

    const double hips = c.instruments[1].pose.position.z;
    Composition seated = c;
    StandEditor::set_posture(seated, newcomer, Posture::seated);
    const bool lap_kept = test::pan(seated.instruments[1]).settings.on_lap && !StandEditor::set_height(seated, 1, 1.0);
    const bool raised = StandEditor::set_height(c, 1, 1.0) && std::fabs(c.instruments[1].pose.position.z - 1.0) < CLOSE;
    report.expect(lap_kept && raised && hips != c.instruments[1].pose.position.z,
                  "a hand pan on a stand raised; one on the lap follows the body");

    // where a human plays: the hands from 25 cm under the elbow to 10 cm above it [PH06]
    const double elbow = StandInstaller::elbow_height(Posture::standing);
    const double hands = catalogue::HAND_PAN.installation.hands_above;
    const HeightRange range = StandEditor::heights(c, 1);
    const bool highest = StandEditor::set_height(c, 1, 2.5) &&
                         std::fabs(c.instruments[1].pose.position.z + hands - (elbow + 0.10)) < CLOSE &&
                         !StandEditor::set_height(c, 1, 3.0);
    const bool lowest = StandEditor::set_height(c, 1, 0.05) &&
                        std::fabs(c.instruments[1].pose.position.z + hands - (elbow - 0.25)) < CLOSE;
    report.expect(highest && lowest && range.holds(StandInstaller::height(BodyPlace::before_hips)) &&
                      elbow > 0.95 && elbow < 1.15,
                  "asked too high or too low: held where a human still plays it, 10 cm over the elbow, 25 cm under; "
                  "installed within that");

    // the whole stand raised: each within its heights, the rise stopped where the first can go no further
    StandEditor::add(c, newcomer, test::hand_pan({}));
    const double first_z = c.instruments[1].pose.position.z, second_z = c.instruments.back().pose.position.z;
    const double made = StandEditor::raise_stand(c, newcomer, 1.0);
    report.expect(made > 0.0 && made < 1.0 &&
                      std::fabs(c.instruments[1].pose.position.z - (first_z + made)) < CLOSE &&
                      std::fabs(c.instruments.back().pose.position.z - (second_z + made)) < CLOSE &&
                      std::fabs(std::max(c.instruments[1].pose.position.z, c.instruments.back().pose.position.z) -
                                range.highest) < CLOSE,
                  "the whole stand raised together, stopped where the first can go no further");
    StandEditor::remove(c, c.instruments.size() - 1);

    StandEditor::rename_player(c, 0, "Percussion");
    StandEditor::rename(c, 0, "Kurd");
    report.expect(c.players[0].name == "Percussion" && c.instruments[0].name == "Kurd" &&
                      !StandEditor::only_moved(unmoved, c),
                  "renamed: more than moved");

    report.expect(StandEditor::remove_player(c, newcomer) && c.players.size() == 2 && c.instruments.size() == 1 &&
                      c.instruments[0].player == 0,
                  "a player taken away with their instruments");
    StandEditor::give(c, 0, 1);
    report.expect(StandEditor::remove_player(c, 0) && c.players.size() == 1 && c.instruments.size() == 1 &&
                      c.instruments[0].player == 0 && !StandEditor::remove_player(c, 0),
                  "the players after them move up one; the last one never taken away");

    // a didgeridoo beside a hand pan
    Composition mouth = one_player();
    const std::optional<std::size_t> blown = StandEditor::add(mouth, 0, didgeridoo::DidgeridooBody{});
    const PlacedInstrument* lips = blown ? &mouth.instruments[*blown] : nullptr;
    const double lips_seated = StandInstaller::height(BodyPlace::seated_lips);
    const double before = 4.0 + AverageBody::metres(body::ABDOMINAL_DEPTH);
    report.expect(lips != nullptr && lips->name == "Didgeridoo 1" && InstrumentBodies::on_body(lips->body) &&
                      !InstrumentBodies::supported(lips->body) && std::fabs(lips->pose.position.x - before) < CLOSE &&
                      std::fabs(lips->pose.position.y - 3.0) < CLOSE &&
                      std::fabs(lips->pose.position.z - lips_seated) < CLOSE && std::fabs(lips->pose.yaw) < CLOSE &&
                      std::fabs(1.5 * std::sin(-lips->pose.pitch * std::numbers::pi / 180.0) - lips_seated) < CLOSE,
                  "a didgeridoo at the seated player's lips, straight before them, its bore down to the floor");
    report.expect(!StandEditor::add(mouth, 0, didgeridoo::DidgeridooBody{}) && mouth.instruments.size() == 2,
                  "a second didgeridoo refused: one pair of lips");
    StandEditor::set_posture(mouth, 0, Posture::standing);
    const PlacedInstrument& upright = mouth.instruments[1];
    report.expect(std::fabs(upright.pose.position.z - StandInstaller::height(BodyPlace::standing_lips)) < CLOSE &&
                      std::fabs(upright.pose.pitch + didgeridoo::MOST_SLOPE) < CLOSE &&
                      InstrumentBodies::supported(upright.body) &&
                      std::fabs(mouth.instruments[0].pose.position.z - StandInstaller::height(BodyPlace::before_hips)) <
                          CLOSE,
                  "standing: the bore at its steepest short of the floor, on its support; the hand pan at the hips");

    // its bore changed: installed again for its length, its wall and tree kept with it
    didgeridoo::BoreDesign longer;
    longer.length = 2.0;
    const bool changed = StandEditor::set_bore(mouth, 1, longer, didgeridoo::BoreWall::termite, 7);
    const auto& bored = std::get<didgeridoo::DidgeridooBody>(mouth.instruments[1].body);
    report.expect(changed && bored.design == longer && bored.wall == didgeridoo::BoreWall::termite && bored.tree == 7 &&
                      !bored.supported &&
                      std::fabs(2.0 * std::sin(-mouth.instruments[1].pose.pitch * std::numbers::pi / 180.0) -
                                StandInstaller::height(BodyPlace::standing_lips)) < CLOSE,
                  "a longer bore: standing, it reaches the floor again, off its support");
    report.expect(!StandEditor::set_bore(mouth, 1, longer, didgeridoo::BoreWall::termite, 7) &&
                      !StandEditor::set_bore(mouth, 0, longer, didgeridoo::BoreWall::smooth, 0),
                  "the same bore again, or a hand pan: nothing changed");
    return report.finish();
}
