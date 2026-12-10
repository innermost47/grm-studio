// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// The cost meter's statistics on known durations (median, 99th percentile between ranks, mean), and its runs: every
// warm-up untimed, at least the runs asked, more while the time budget lasts; paced, one run a period, the waits
// between them not counted.
#include <chrono>
#include <cmath>
#include <cstddef>
#include <vector>

#include "kit/cost_meter.hpp"
#include "support/test_report.hpp"

using namespace grms;

int main()
{
    test::TestReport report("cost_meter");

    // 1 to 101 seconds, shuffled: the median is 51, the 99th percentile the 100th rank (100 = 0.99 * 100 + 1)
    std::vector<double> seconds;
    for (std::size_t i = 0; i < 101; ++i)
        seconds.push_back(static_cast<double>((i * 37) % 101 + 1));
    const CostStats known = CostMeter::stats(seconds);
    report.expect(known.runs == 101, "every duration is counted");
    report.expect_near(known.median, 51.0, 1e-12, "the median of 1..101 is 51");
    report.expect_near(known.p99, 100.0, 1e-12, "the 99th percentile of 1..101 is 100");
    report.expect_near(known.mean, 51.0, 1e-12, "the mean of 1..101 is 51");
    // sqrt(101) / 2 ranks each side of the median, read as quantiles over the 100 gaps between 1..101
    report.expect_near(known.median_sigma, 0.5 * std::sqrt(101.0) * 100.0 / 101.0, 1e-9,
                       "the median's sigma is sqrt(n) / 2 ranks");

    // between two ranks: the median of four values is halfway between the middle two
    std::vector<double> four{4.0, 1.0, 3.0, 2.0};
    const CostStats even = CostMeter::stats(four);
    report.expect_near(even.median, 2.5, 1e-12, "an even count's median lies between its middle values");
    report.expect_near(even.p99, 3.97, 1e-12, "the 99th percentile is read between the two nearest ranks");

    std::vector<double> one{0.25};
    const CostStats single = CostMeter::stats(one);
    report.expect(single.median == 0.25 && single.p99 == 0.25 && single.mean == 0.25, "one run is its own statistics");
    std::vector<double> none;
    report.expect(CostMeter::stats(none).runs == 0, "no run, no statistics");

    std::size_t calls = 0;
    const CostStats counted = CostMeter::measure([&calls] { ++calls; }, 5, 20, 0.0);
    report.expect(counted.runs == 20 && calls == 25, "warm-up runs are not timed, the runs asked are");
    calls = 0;
    const CostStats timed = CostMeter::measure([&calls] { ++calls; }, 0, 1, 0.01);
    report.expect(timed.runs == calls && timed.runs > 1, "runs go on while the time budget lasts");
    report.expect(timed.median >= 0.0 && timed.p99 >= timed.median, "measured durations are ordered");

    // paced: the waits between runs are not counted, and the runs keep to the period
    calls = 0;
    const auto start = std::chrono::steady_clock::now();
    const CostStats paced = CostMeter::measure_paced([&calls] { ++calls; }, 0.002, 2, 20);
    const double elapsed = std::chrono::duration<double>(std::chrono::steady_clock::now() - start).count();
    report.expect(paced.runs == 20 && calls == 22, "paced: warm-up runs untimed, the runs asked timed");
    report.expect(paced.p99 < 0.001, "paced: the waits between runs are not counted");
    report.expect(elapsed >= 22 * 0.002 * 0.99, "paced: one run a period");
    return report.finish();
}
