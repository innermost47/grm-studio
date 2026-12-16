// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// Measures what the audio thread spends on a scene on the machine the studio runs on, at start-up and on the solver
// thread, in about a second (constants/budget.hpp): a few small scenes played block after block on one thread solve
// the cost network (scene/cost_network.hpp), once the processor has reached its working speed; how much slower their
// worst blocks are than their typical ones (the median of the scenes' p99 over median) gives the margin; a scene of
// two sources per thread, each block started at its time as a sound card asks, gives how well the threads share the
// sources (models/machine_costs.hpp). The scenes are heard in `designer`'s room, the source and the listener at
// places given as shares of its size (constants/budget.hpp): what a path costs does not depend on where it goes. They
// move: every block brings each source a design for the head turned a little, staged as the audio graph stages them,
// so what is measured is a scene's worst steady state, every path crossfading.
#pragma once

#include <algorithm>
#include <array>
#include <chrono>
#include <cstddef>
#include <cstdint>
#include <span>
#include <vector>

#include "constants/budget.hpp"
#include "kit/cost_meter.hpp"
#include "kit/realtime_workers.hpp"
#include "models/cost_case.hpp"
#include "models/cost_stats.hpp"
#include "models/cost_timing.hpp"
#include "models/machine_costs.hpp"
#include "models/pose.hpp"
#include "models/source_design.hpp"
#include "models/vector3.hpp"
#include "scene/cost_network.hpp"
#include "scene/room_scene.hpp"
#include "scene/scene_designer.hpp"
#include "scene/sources/omnidirectional.hpp"

namespace grms
{
class CostProbe
{
public:
    // the machine's costs at `designer`'s rate, `block` samples at a time, the audio thread and `threads - 1` helpers
    static MachineCosts measure(const SceneDesigner& designer, int block, std::size_t threads)
    {
        const CostTiming timing{budget::PROBE_WARMUP_SECONDS, budget::PROBE_SECONDS, budget::PROBE_MIN_RUNS};
        MachineCosts costs;
        costs.sample_rate = designer.sample_rate();
        costs.block = block;
        costs.threads = std::max<std::size_t>(1, threads);

        spin_up();
        std::vector<CostCase> cases{measured(designer, 0, 1, block, timing)};
        for (const auto& [sources, paths] : budget::PROBE_SCENES)
            cases.push_back(measured(designer, sources, paths, block, timing));
        costs.model = CostNetwork::solve(cases);
        std::vector<double> margins;
        for (const CostCase& c : cases)
            margins.push_back(c.cost.p99 / c.cost.median);
        std::ranges::sort(margins);
        costs.margin = std::max(1.0, margins[margins.size() / 2]); // the scenes' typical margin, not their worst

        if (costs.threads > 1)
        {
            RealtimeWorkers workers(costs.threads - 1, 0.0);
            const std::size_t sources = budget::PROBE_PARALLEL_SOURCES_PER_THREAD * costs.threads;
            CostTiming paced = timing;
            paced.paced = true;
            paced.min_runs = budget::PROBE_PACED_RUNS;
            const CostCase shared = measured(designer, sources, budget::PROBE_PARALLEL_PATHS, block, paced, &workers);
            const auto b = static_cast<double>(block);
            const double work = static_cast<double>(sources) * b *
                                (costs.model.source.value + static_cast<double>(shared.paths) * costs.model.path.value);
            const double spent = shared.cost.median - b * costs.model.tail.value;
            if (spent > 0.0)
                costs.efficiency = std::min(1.0, work / (static_cast<double>(costs.threads) * spent));
        }
        return costs;
    }

    // `sources` sources (0: the tail alone) of `paths` paths each in `designer`'s room, rendered `block` at a time
    // and timed; the paths the sources actually have (fewer where the room has fewer images)
    static CostCase measured(const SceneDesigner& designer, std::size_t sources, std::size_t paths, int block,
                             const CostTiming& timing, RealtimeWorkers* workers = nullptr)
    {
        const double rate = designer.sample_rate();
        const Pose source = place(designer, budget::PROBE_SOURCE_PLACE);
        const Pose listener = place(designer, budget::PROBE_LISTENER_PLACE);
        Pose turned = listener;
        turned.yaw += budget::PROBE_TURN_DEGREES;
        const std::size_t asked = std::max<std::size_t>(1, paths);
        const std::array<SourceDesign, 2> designs{designer.source(source, Omnidirectional(), listener, asked),
                                                  designer.source(source, Omnidirectional(), turned, asked)};
        const std::size_t most = std::max(designs[0].paths.size(), designs[1].paths.size());
        RoomScene scene;
        scene.prepare(rate, designer.air(), sources, most, sources * most, designer.max_delay(), block);
        scene.use(workers);
        scene.set(designer.room());
        for (std::size_t s = 0; s < sources; ++s)
            scene.set(s, designs[0]);
        std::size_t next = 1;
        const std::vector<float> input = noise(static_cast<std::size_t>(block));
        const std::vector<const float*> inputs(sources, input.data());
        std::vector<float> left(static_cast<std::size_t>(block)), right(left.size());
        const auto work = [&] {
            for (std::size_t s = 0; s < sources; ++s)
                scene.stage(s, designs[next]);
            next = 1 - next;
            scene.render(inputs, left.data(), right.data(), block);
        };
        const auto warmup = static_cast<std::size_t>(timing.warmup_seconds * rate / block) + 1;
        const CostStats cost = timing.paced ? CostMeter::measure_paced(work, block / rate, warmup, timing.min_runs)
                                            : CostMeter::measure(work, warmup, timing.min_runs, timing.seconds);
        return {sources, sources == 0 ? 0 : most, block, cost};
    }

private:
    // work until the processor reaches its working speed
    static void spin_up()
    {
        using Clock = std::chrono::steady_clock;
        const auto until = Clock::now() + std::chrono::duration_cast<Clock::duration>(
                                              std::chrono::duration<double>(budget::PROBE_SPIN_UP_SECONDS));
        volatile double sink = 1.0;
        while (Clock::now() < until)
            for (int i = 0; i < 1000; ++i)
                sink = sink * 1.0000001 + 1e-9;
    }

    // a place in `designer`'s room, given as shares of its size
    static Pose place(const SceneDesigner& designer, const std::array<double, 3>& share)
    {
        const Vector3& size = designer.room_size();
        return {{share[0] * size.x, share[1] * size.y, share[2] * size.z}};
    }

    // uniform noise in [-0.5, 0.5], the same every time: the quick generator ranqd1 of Numerical Recipes (2nd ed.,
    // section 7.1)
    static std::vector<float> noise(std::size_t count)
    {
        std::vector<float> samples(count);
        std::uint32_t state = 47;
        for (float& x : samples)
        {
            state = state * 1664525u + 1013904223u;
            x = static_cast<float>(state >> 8) / static_cast<float>(1u << 24) - 0.5f;
        }
        return samples;
    }
};
} // namespace grms
