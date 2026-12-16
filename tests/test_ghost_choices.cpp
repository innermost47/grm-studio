// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// Which others a roll shows (session/parts/ghost_choices.hpp; Anthony, 16/12/2026): at first those near its player,
// their own other instrument and another player's within 2.1 m on the floor (not one farther, whatever its height),
// never itself; the composer's ticks over that, either way; an instrument taken away forgotten, the later ones moved
// down (session/players/stand_editor.hpp).
#include <vector>

#include "constants/session.hpp"
#include "models/composition.hpp"
#include "models/ghost_choice.hpp"
#include "models/handpan/placed_hand_pan.hpp"
#include "models/player.hpp"
#include "session/parts/ghost_choices.hpp"
#include "session/players/stand_editor.hpp"
#include "support/test_report.hpp"

using namespace grms;

int main()
{
    test::TestReport report("ghost_choices");

    std::vector<Player> players(3);
    players[0].place.position = {4.0, 3.0, 0.0};
    players[1].place.position = {5.5, 3.0, 0.0};
    players[2].place.position = {1.0, 3.0, 0.0};
    std::vector<handpan::PlacedHandPan> pans(4);
    pans[0].player = 0;
    pans[0].pose.position = {4.3, 3.0, 0.6};
    pans[1].player = 0; // the same player's other one
    pans[1].pose.position = {4.3, 3.5, 0.6};
    pans[2].player = 1; // 2 m away on the floor, high on a stand
    pans[2].pose.position = {6.0, 3.0, 1.4};
    pans[3].player = 2; // 3 m away
    pans[3].pose.position = {1.0, 3.0, 0.6};
    const auto shown = [&](std::size_t other) { return GhostChoices::shown(players, pans, 0, other); };
    report.expect(!shown(0) && shown(1) && shown(2) && !shown(3) && session::NEARBY == 2.1,
                  "at first: the player's own other one and those within 2.1 m on the floor, never itself");

    GhostChoices::set(pans, 0, 3, true);
    GhostChoices::set(pans, 0, 1, false);
    report.expect(shown(3) && !shown(1) && shown(2) && pans[0].others.size() == pans.size(),
                  "the composer's ticks over that, either way");

    Composition c;
    c.players = players;
    c.hand_pans = pans;
    c.parts.resize(pans.size());
    StandEditor::remove_hand_pan(c, 1);
    report.expect(c.hand_pans[0].others ==
                      std::vector<GhostChoice>{GhostChoice::nearby, GhostChoice::nearby, GhostChoice::shown},
                  "an instrument taken away forgotten, the later ones moved down");
    return report.finish();
}
