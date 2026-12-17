// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// One player's stand (modules/players/stand_planner.hpp): a hand pan alone takes both hands; a shaker added takes the
// weak hand and leaves the hand pan the strong one (the other side for a left-handed player); a guitar refuses a hand
// pan but takes a kick pedal; a didjeridoo takes a hand unless it stands on its support, the voice when it is free;
// Anthony's stand (a hand pan, a shaker, a kick pedal on a cajon, a hi-hat, a didjeridoo on its stand) fits one body;
// the first instrument that cannot join is refused, with what it asked.
#include <string>
#include <vector>

#include "constants/catalogue.hpp"
#include "models/limb_set.hpp"
#include "modules/players/stand_planner.hpp"
#include "support/stand_kinds.hpp"
#include "support/test_report.hpp"

using namespace grms;
using namespace grms::test::stand_kinds;

int main()
{
    test::TestReport report("stand_planner");
    const InstrumentKind* pan = &catalogue::HAND_PAN;
    const auto right = Handedness::right_handed;

    StandPlan plan = StandPlanner::plan({{pan}}, right);
    report.expect(!plan.refused && plan.of(0) == HANDS, "a hand pan alone: both hands strike it");

    plan = StandPlanner::plan({{pan}, {&SHAKER}}, right);
    report.expect(!plan.refused && plan.of(1) == LimbSet{Limb::left_hand} && plan.of(0) == LimbSet{Limb::right_hand},
                  "a shaker added: in the weak hand, the hand pan played with the strong one");
    plan = StandPlanner::plan({{pan}, {&SHAKER}}, Handedness::left_handed);
    report.expect(!plan.refused && plan.of(1) == LimbSet{Limb::right_hand} && plan.of(0) == LimbSet{Limb::left_hand},
                  "and the other way round for a left-handed player");
    plan = StandPlanner::plan({{pan}, {&SHAKER}, {&SHAKER}}, right);
    report.expect(plan.refused && plan.refused->instrument == 2 && plan.limbs.empty(),
                  "two shakers and a hand pan: no hand left to strike, the second shaker refused");

    plan = StandPlanner::plan({{&GUITAR}, {pan}}, right);
    report.expect(plan.refused && plan.refused->instrument == 1 && plan.refused->demand == 0 &&
                      std::string(pan->demands[plan.refused->demand].what) == "strikes the fields",
                  "a guitar holds both hands: a hand pan refused, and why");
    plan = StandPlanner::plan({{pan}, {&GUITAR}}, right);
    report.expect(plan.refused && plan.refused->instrument == 1, "the guitar refused when the hand pan came first");
    plan = StandPlanner::plan({{&GUITAR}, {&KICK_PEDAL}}, right);
    report.expect(!plan.refused && plan.of(0) == HANDS && plan.of(1) == LimbSet{Limb::right_foot},
                  "a guitar and a kick pedal: the feet are free, the strong one on the pedal");

    plan = StandPlanner::plan({{pan}, {&catalogue::DIDGERIDOO}}, right);
    report.expect(!plan.refused && plan.of(1) == LimbSet{Limb::mouth, Limb::voice, Limb::left_hand} &&
                      plan.of(0) == LimbSet{Limb::right_hand},
                  "a didjeridoo held: the lips, the voice, the weak hand; the hand pan the strong one");
    plan = StandPlanner::plan({{pan}, {&catalogue::DIDGERIDOO, true}}, right);
    report.expect(!plan.refused && plan.of(1) == LimbSet{Limb::mouth, Limb::voice} && plan.of(0) == HANDS,
                  "on its stand: both hands back to the hand pan");
    plan = StandPlanner::plan({{&catalogue::DIDGERIDOO, true}, {&catalogue::DIDGERIDOO, true}}, right);
    report.expect(plan.refused && plan.refused->instrument == 1 && plan.refused->demand == 0,
                  "two didjeridoos: one pair of lips, the second refused for its breath");

    plan = StandPlanner::plan({{pan}, {&SHAKER}, {&KICK_PEDAL}, {&HI_HAT}, {&catalogue::DIDGERIDOO, true}}, right);
    report.expect(!plan.refused && plan.of(0) == LimbSet{Limb::right_hand} && plan.of(1) == LimbSet{Limb::left_hand} &&
                      plan.of(2) == LimbSet{Limb::right_foot} &&
                      plan.limbs[3][0] == LimbSet{Limb::left_foot} && plan.limbs[3][1] == LimbSet{Limb::right_hand} &&
                      plan.of(4) == LimbSet{Limb::mouth, Limb::voice},
                  "one musician's stand: hand pan, shaker, kick pedal, hi-hat, didjeridoo on its stand");
    plan = StandPlanner::plan({{pan}, {&SHAKER}, {&KICK_PEDAL}, {&HI_HAT}, {&catalogue::DIDGERIDOO}}, right);
    report.expect(plan.refused && plan.refused->instrument == 4 && plan.refused->demand == 2,
                  "the same without the didjeridoo's stand: no hand left to hold it, refused for that");

    plan = StandPlanner::plan({{&SHAKER}, {pan}}, right);
    report.expect(!plan.refused && plan.of(0) == LimbSet{Limb::left_hand} && plan.of(1) == LimbSet{Limb::right_hand},
                  "a held limb chosen before those that strike, whatever the order");
    plan = StandPlanner::plan({}, right);
    report.expect(!plan.refused && plan.limbs.empty(), "no instrument: nothing to plan");
    return report.finish();
}
