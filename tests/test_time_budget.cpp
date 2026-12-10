// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// The time budget, on simulated costs (the same on every machine): one thread's scene takes every path that fits in
// the share of the block and not one more; on four threads the work is shared, but a source alone is never heard
// faster than its own work; a share or costs out of range are refused.
#include <cstddef>
#include <optional>
#include <stdexcept>
#include <vector>

#include "models/machine_costs.hpp"
#include "models/scene_time.hpp"
#include "scene/path_allocation.hpp"
#include "scene/time_budget.hpp"
#include "support/test_report.hpp"

using namespace grms;

namespace
{
// 48 kHz, blocks of 128; a tail of 1 us a sample, a path of 30 ns, a source of 5 ns; bad blocks 1.5 times typical ones
SceneTime simulated(std::size_t threads, double efficiency, double share)
{
    SceneTime time;
    time.costs.sample_rate = 48000.0;
    time.costs.block = 128;
    time.costs.threads = threads;
    time.costs.model.tail = {1e-6, 0.01};
    time.costs.model.source = {5e-9, 0.05};
    time.costs.model.path = {3e-8, 0.01};
    time.costs.margin = 1.5;
    time.costs.efficiency = efficiency;
    time.share = share;
    return time;
}

std::size_t total(const std::vector<std::size_t>& counts)
{
    std::size_t sum = 0;
    for (const std::size_t n : counts)
        sum += n;
    return sum;
}

bool refused(const SceneTime& time)
{
    try
    {
        const TimeBudget budget(time);
    }
    catch (const std::invalid_argument&)
    {
        return true;
    }
    return false;
}
} // namespace

int main()
{
    test::TestReport report("time_budget");
    // every source with far more images than the time allows, energies falling
    const std::vector<double> images = [] {
        std::vector<double> e(1000);
        for (std::size_t i = 0; i < e.size(); ++i)
            e[i] = 1.0 / static_cast<double>(i + 1);
        return e;
    }();

    // one thread, half the block (1.333 ms): 1.5 x 128 (1 us + 5 ns + P 30 ns) <= 1.333 ms -> P = 197
    const TimeBudget alone(simulated(1, 1.0, 0.5));
    const std::vector<std::vector<double>> one{images};
    const auto afford = [&](const TimeBudget& budget) {
        return [&budget](const std::vector<std::size_t>& counts, std::size_t s) { return budget.affords(counts, s); };
    };
    const std::vector<std::size_t> fitted = PathAllocation::allocate(one, 100000, afford(alone));
    report.expect(fitted == std::vector<std::size_t>{197}, "one thread: every path that fits, 197");
    report.expect(alone.seconds(fitted) <= alone.allowed() && alone.seconds(fitted, 0) > alone.allowed(),
                  "within the share of the block, and one more would not be");

    // four threads doing half of what four lone cores would: eight sources share the work (twice the paths of one
    // thread, the tail apart), while one source alone gets no more than its own work allows
    const TimeBudget shared(simulated(4, 0.5, 0.5));
    const std::vector<std::vector<double>> eight(8, images);
    const std::vector<std::size_t> spread = PathAllocation::allocate(eight, 100000, afford(shared));
    report.expect(total(spread) > 2 * 197 - 8 && shared.seconds(spread) <= shared.allowed(),
                  "four threads at half their worth: about twice the paths of one, within the share");
    report.expect(PathAllocation::allocate(one, 100000, afford(shared)) == fitted,
                  "a source alone is heard by one thread: no more paths than one thread affords");

    report.expect(refused(simulated(1, 1.0, 0.0)) && refused(simulated(1, 1.0, 1.5)),
                  "a share of the block out of (0, 1] is refused");
    SceneTime unmeasured = simulated(1, 1.0, 0.5);
    unmeasured.costs.sample_rate = 0.0;
    report.expect(refused(unmeasured), "costs never measured are refused");
    return report.finish();
}
