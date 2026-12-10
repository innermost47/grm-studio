// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// A session opened (session/studio_session.hpp): the 8 m test studio, the KEMAR, 48 kHz, blocks of 128, two threads,
// a hand pan in D Kurd in front of the listener. The machine is measured at that rate and block; the scene is the hand
// pan's ten points, within half of each block; a note sent is heard; the listener moved, the scene is designed again
// and the hand pan still heard; a head not measured at the rate asked is refused.
#include <algorithm>
#include <cmath>
#include <cstddef>
#include <memory>
#include <stdexcept>
#include <vector>

#include "constants/handpan/scales.hpp"
#include "models/note_event.hpp"
#include "models/pose.hpp"
#include "models/scene_design.hpp"
#include "models/studio_setup.hpp"
#include "session/studio_session.hpp"
#include "support/test_report.hpp"
#include "support/test_rooms.hpp"

using namespace grms;

namespace
{
constexpr double RATE = 48000.0;
constexpr int BLOCK = 128;
constexpr int BLOCKS = 300;

// the loudest sample heard over BLOCKS blocks, a note sent before the first
float heard(StudioSession& session, int note)
{
    session.play({0, 0, note, 100});
    std::vector<float> left(BLOCK), right(BLOCK);
    float peak = 0.0f;
    for (int b = 0; b < BLOCKS; ++b)
    {
        session.graph().process(left.data(), right.data(), BLOCK);
        for (int n = 0; n < BLOCK; ++n)
            peak = std::max({peak, std::fabs(left[static_cast<std::size_t>(n)]),
                             std::fabs(right[static_cast<std::size_t>(n)])});
    }
    return peak;
}
} // namespace

int main()
{
    test::TestReport report("studio_session");
    StudioSetup setup;
    setup.room = RoomFinishes::finished(test::TEST_ROOM_SIZES[1], RoomFinish::studio);
    setup.sample_rate = RATE;
    setup.block = BLOCK;
    setup.threads = 2;
    setup.listener = {{4.5, 3.0, 1.2}, 180.0};
    handpan::PlacedHandPan pan;
    pan.settings.notes.assign(handpan::D_KURD.begin(), handpan::D_KURD.end());
    pan.pose = {{3.0, 3.0, 0.8}};
    setup.hand_pans.push_back(pan);

    StudioSession session(GRMS_SADIE2_DIR, setup);
    report.expect(session.costs().sample_rate == RATE && session.costs().block == BLOCK &&
                      session.costs().threads == 2 && session.costs().model.path.value > 0.0,
                  "the machine measured at the session's rate and block, on its threads");
    session.wait_idle();
    const std::shared_ptr<const SceneDesign> first = session.scene();
    report.expect(first != nullptr && first->sources.size() == handpan::D_KURD.size() + 1 && !session.scene_error(),
                  "the scene: the hand pan's ten points");
    report.expect(session.instruments().size() == 1 && session.instruments()[0].points.size() == 10,
                  "the hand pan placed, its points in its axes");
    report.expect(heard(session, handpan::D_KURD[0]) > 0.0f, "a note sent is heard");

    session.move_listener({{5.0, 2.0, 1.2}, 150.0});
    session.wait_idle();
    report.expect(session.scene() != first && !session.scene_error(), "the listener moved: the scene designed again");
    report.expect(heard(session, handpan::D_KURD[4]) > 0.0f, "and the hand pan still heard");

    bool refused = false;
    try
    {
        StudioSetup unmeasured = setup;
        unmeasured.sample_rate = 22050.0;
        StudioSession wrong(GRMS_SADIE2_DIR, unmeasured);
    }
    catch (const std::invalid_argument&)
    {
        refused = true;
    }
    report.expect(refused, "a head not measured at the rate asked is refused");
    return report.finish();
}
