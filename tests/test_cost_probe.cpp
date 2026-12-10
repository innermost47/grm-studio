// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// The start-up probe measures the machine in the 8 m test studio, through the KEMAR of SADIE II, quickly: well under
// two seconds for one thread and for four. What it finds is a machine's: a tail and a path that cost something, worst
// blocks no faster than typical ones, threads that do some of the work and never more than all of it. Timings depend
// on the machine: only what holds on every machine is checked.
#include <chrono>
#include <cstddef>

#include "models/air_conditions.hpp"
#include "models/hrir_set.hpp"
#include "models/listener_head.hpp"
#include "models/machine_costs.hpp"
#include "scene/cost_probe.hpp"
#include "scene/listener/head_files.hpp"
#include "scene/listener/sofa_reader.hpp"
#include "scene/scene_designer.hpp"
#include "support/test_report.hpp"
#include "support/test_rooms.hpp"

using namespace grms;

int main()
{
    test::TestReport report("cost_probe");
    constexpr double RATE = 48000.0;
    constexpr int BLOCK = 128;
    const HrirSet kemar = SofaReader::load(*HeadFiles(GRMS_SADIE2_DIR).at(ListenerHead::kemar, RATE));
    const SceneDesigner designer(kemar, RoomFinishes::finished(test::TEST_ROOM_SIZES[1], RoomFinish::studio),
                                 AirConditions{}, RATE);

    for (const std::size_t threads : {std::size_t{1}, std::size_t{4}})
    {
        const auto start = std::chrono::steady_clock::now();
        const MachineCosts costs = CostProbe::measure(designer, BLOCK, threads);
        const double took = std::chrono::duration<double>(std::chrono::steady_clock::now() - start).count();
        const bool efficient = threads == 1 ? costs.efficiency == 1.0
                                            : costs.efficiency > 0.0 && costs.efficiency <= 1.0;
        report.expect(costs.sample_rate == RATE && costs.block == BLOCK && costs.threads == threads,
                      "the probe says what it measured: rate, block, threads");
        report.expect(costs.model.tail.value > 0.0 && costs.model.path.value > 0.0 && costs.margin >= 1.0 && efficient,
                      "a tail and a path cost something, worst blocks are no faster, threads do part of the work");
        report.expect(took < 2.0, "the probe takes well under two seconds");
    }
    return report.finish();
}
