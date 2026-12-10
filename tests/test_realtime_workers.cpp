// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// The helper threads share a run's jobs with the calling thread: every index is run exactly once, run after run, and
// all are done when run() returns; whether the helpers spin between runs or sleep; with no helper, the calling thread
// does everything; the helpers start with what the application asked and stop when the workers go.
#include <atomic>
#include <chrono>
#include <cstddef>
#include <thread>
#include <vector>

#include "kit/realtime_workers.hpp"
#include "support/test_report.hpp"

using namespace grms;

namespace
{
// `runs` runs of 1 to 64 jobs: each index of each run counted once, and all counted before run() returns
bool every_index_once(RealtimeWorkers& workers, std::size_t runs)
{
    std::vector<std::atomic<int>> counts(64);
    bool exact = true;
    for (std::size_t r = 0; r < runs; ++r)
    {
        const std::size_t count = r % 64 + 1;
        for (std::atomic<int>& c : counts)
            c.store(0, std::memory_order_relaxed);
        auto job = [&](std::size_t i) { counts[i].fetch_add(1, std::memory_order_relaxed); };
        workers.run(count, job);
        for (std::size_t i = 0; i < counts.size(); ++i)
            exact = exact && counts[i].load(std::memory_order_relaxed) == (i < count ? 1 : 0);
    }
    return exact;
}
} // namespace

int main()
{
    test::TestReport report("realtime_workers");

    {
        RealtimeWorkers spinning(3, 0.01);
        report.expect(every_index_once(spinning, 3000), "spinning helpers: every index once, all done on return");
    }
    {
        RealtimeWorkers sleeping(3, 0.0);
        report.expect(every_index_once(sleeping, 3000), "sleeping helpers: every index once, all done on return");
    }
    {
        RealtimeWorkers none(0, 0.0);
        std::vector<std::thread::id> who(8);
        auto job = [&](std::size_t i) { who[i] = std::this_thread::get_id(); };
        none.run(who.size(), job);
        bool caller = true;
        for (const std::thread::id id : who)
            caller = caller && id == std::this_thread::get_id();
        report.expect(caller, "with no helper, the calling thread runs every job");
    }
    {
        std::atomic<int> started{0};
        {
            const RealtimeWorkers workers(4, 0.0, [&] { started.fetch_add(1); });
        }
        report.expect(started.load() == 4, "each helper starts with what the application asked, and stops");
    }

    // the helpers do take part: long jobs end in less time than one thread alone would take
    {
        RealtimeWorkers workers(3, 0.01);
        std::vector<std::thread::id> who(64);
        auto job = [&](std::size_t i) {
            who[i] = std::this_thread::get_id();
            const auto until = std::chrono::steady_clock::now() + std::chrono::microseconds(200);
            while (std::chrono::steady_clock::now() < until)
            {
            }
        };
        workers.run(who.size(), job);
        std::size_t helped = 0;
        for (const std::thread::id id : who)
            helped += id != std::this_thread::get_id() ? 1 : 0;
        report.expect(helped > 0, "the helpers take jobs of the run");
    }
    return report.finish();
}
