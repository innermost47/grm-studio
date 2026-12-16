// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// Who plays, changed on what is composed (session/players/stand_editor.hpp; Anthony, 16/12/2026): a hand pan added to
// a player's stand, installed beside the first, named after the others; refused, saying which demand, to a body whose
// hands a guitar holds; taken away, every card forgetting it; given to another player, installed in their stand; a
// player added beside the last (on their left, else their right, else the middle of the room); taken away with their
// instruments, never the last one; moved, their stand following; standing, their stand installed again; renamed.
#include <cmath>
#include <cstddef>
#include <optional>
#include <string>
#include <vector>

#include "constants/catalogue.hpp"
#include "constants/handpan/scales.hpp"
#include "constants/handpan/sound.hpp"
#include "models/composition.hpp"
#include "session/players/stand_editor.hpp"
#include "session/players/stand_installer.hpp"
#include "support/stand_kinds.hpp"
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
    StandEditor::add_hand_pan(c, 0, kurd);
    c.parts[0] = {{"Groove", {}}};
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
    report.expect(c.hand_pans.size() == 1 && c.hand_pans[0].name == "Hand pan 1" && c.hand_pans[0].settings.on_lap &&
                      near(c.hand_pans[0].pose, StandInstaller::install(c.players[0], catalogue::HAND_PAN, 0).pose),
                  "a hand pan added to a stand: on the seated player's lap, named");

    const std::optional<std::size_t> second = StandEditor::add_hand_pan(c, 0, kurd);
    report.expect(second == 1 && c.hand_pans[1].name == "Hand pan 2" && !c.hand_pans[1].settings.on_lap &&
                      c.parts.size() == 2 && c.parts[1].empty() &&
                      near(c.hand_pans[1].pose, StandInstaller::install(c.players[0], catalogue::HAND_PAN, 1).pose),
                  "a second one beside the first, on a stand, no parts yet");

    const Admission guitar = StandEditor::admit(c, 0, test::stand_kinds::GUITAR);
    report.expect(guitar.refused == Admission::Refused::body && guitar.demand == 0 &&
                      StandEditor::admit(c, 0, catalogue::HAND_PAN).admitted(),
                  "a guitar refused to hands that strike hand pans, saying which demand; a third hand pan admitted");

    Composition crowded = c;
    std::size_t held = 2;
    while (StandEditor::admit(crowded, 0, catalogue::HAND_PAN).admitted() && held < 16)
    {
        StandEditor::add_hand_pan(crowded, 0, {62, 69});
        ++held;
    }
    report.expect(StandEditor::admit(crowded, 0, catalogue::HAND_PAN).refused == Admission::Refused::reach &&
                      held == 3 && held <= static_cast<std::size_t>(handpan::MAX_PANS_PER_PLAYER),
                  "three hand pans, before and on either side; a fourth would lie behind the shoulders, refused so");

    c.conductor.sections[0].variants = {{{0, 0}}};
    StandEditor::remove_hand_pan(c, 0);
    report.expect(c.hand_pans.size() == 1 && c.hand_pans[0].name == "Hand pan 2" && c.parts.size() == 1 &&
                      c.parts[0].empty() && c.conductor.sections[0].variants[0].parts == std::vector<int>{0},
                  "a hand pan taken away: its parts with it, every card forgetting it");
    StandEditor::add_hand_pan(c, 0, kurd);
    report.expect(c.hand_pans[1].name == "Hand pan 1", "a new one named with the first name free");

    const std::size_t newcomer = StandEditor::add_player(c, ROOM);
    report.expect(newcomer == 1 && c.players[1].name == "Player 2" &&
                      near(c.players[1].place, {{4.0, 3.0 + body::PLAYERS_APART, 0.0}, 0.0}),
                  "a player added on the last one's left, facing the same way");
    c.players[1].place = {{4.0, ROOM.y - 0.5, 0.0}, 0.0};
    const std::size_t third = StandEditor::add_player(c, ROOM);
    report.expect(near(c.players[third].place, {{4.0, ROOM.y - 0.5 - body::PLAYERS_APART, 0.0}, 0.0}),
                  "on their right when the wall is on their left");

    report.expect(StandEditor::give_hand_pan(c, 1, newcomer) && c.hand_pans[1].player == newcomer &&
                      c.hand_pans[1].settings.on_lap &&
                      near(c.hand_pans[1].pose, StandInstaller::install(c.players[newcomer], catalogue::HAND_PAN, 0).pose),
                  "a hand pan given to another player: installed in their stand, on their lap");

    const Pose to{{2.0, 2.0, 0.0}, 90.0};
    const Pose expected = StandInstaller::follow(c.players[newcomer].place, to, c.hand_pans[1].pose);
    const Composition unmoved = c;
    StandEditor::move_player(c, newcomer, to);
    report.expect(near(c.players[newcomer].place, to) && near(c.hand_pans[1].pose, expected) &&
                      StandEditor::only_moved(unmoved, c),
                  "a player moved, their stand following: only moved");

    StandEditor::set_posture(c, newcomer, Posture::standing);
    report.expect(!c.hand_pans[1].settings.on_lap &&
                      std::fabs(c.hand_pans[1].pose.position.z - StandInstaller::height(BodyPlace::before_hips)) < CLOSE,
                  "a player standing: their hand pan on a stand at the height of their hips");

    const double hips = c.hand_pans[1].pose.position.z;
    Composition seated = c;
    StandEditor::set_posture(seated, newcomer, Posture::seated);
    const bool lap_kept = seated.hand_pans[1].settings.on_lap && !StandEditor::set_height(seated, 1, 1.0);
    const bool raised = StandEditor::set_height(c, 1, 1.0) && std::fabs(c.hand_pans[1].pose.position.z - 1.0) < CLOSE;
    const bool too_high = !StandEditor::set_height(c, 1, 2.5);
    const bool under_floor = !StandEditor::set_height(c, 1, 0.05);
    report.expect(lap_kept && raised && too_high && under_floor && hips != c.hand_pans[1].pose.position.z,
                  "a hand pan on a stand raised; one on the lap follows the body; none out of reach nor in the floor");

    StandEditor::rename_player(c, 0, "Percussion");
    StandEditor::rename_hand_pan(c, 0, "Kurd");
    report.expect(c.players[0].name == "Percussion" && c.hand_pans[0].name == "Kurd" &&
                      !StandEditor::only_moved(unmoved, c),
                  "renamed: more than moved");

    report.expect(StandEditor::remove_player(c, newcomer) && c.players.size() == 2 && c.hand_pans.size() == 1 &&
                      c.hand_pans[0].player == 0,
                  "a player taken away with their instruments");
    StandEditor::give_hand_pan(c, 0, 1);
    report.expect(StandEditor::remove_player(c, 0) && c.players.size() == 1 && c.hand_pans.size() == 1 &&
                      c.hand_pans[0].player == 0 && !StandEditor::remove_player(c, 0),
                  "the players after them move up one; the last one never taken away");
    return report.finish();
}
