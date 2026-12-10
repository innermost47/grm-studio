// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// The time a piece of work takes on this machine, run after run: warmed up first (caches, branch predictors, the
// state the work leaves behind), then run until a time budget is spent (and at least a number of runs), each run timed
// on the steady clock; or paced, started once a period as an audio callback is. The median says what it typically
// costs, the 99th percentile what a deadline must allow.
#pragma once

#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstddef>
#include <numeric>
#include <thread>
#include <vector>

#include "models/cost_stats.hpp"

namespace grms
{
class CostMeter
{
public:
    // `work` run `warmup` times untimed, then timed until `budget_seconds` are spent and at least `min_runs` are done
    template <class Work>
    static CostStats measure(Work&& work, std::size_t warmup, std::size_t min_runs, double budget_seconds)
    {
        using Clock = std::chrono::steady_clock;
        for (std::size_t i = 0; i < warmup; ++i)
            work();
        std::vector<double> seconds;
        const auto start = Clock::now();
        while (seconds.size() < std::max<std::size_t>(min_runs, 1) ||
               std::chrono::duration<double>(Clock::now() - start).count() < budget_seconds)
        {
            const auto before = Clock::now();
            work();
            seconds.push_back(std::chrono::duration<double>(Clock::now() - before).count());
        }
        return stats(seconds);
    }

    // `work` started once every `period_seconds`, as an audio callback is: `warmup` times untimed, then `runs` times,
    // each run timed alone (the waits between runs are not counted). Threads that sleep between blocks are woken as
    // they would be in the studio.
    template <class Work>
    static CostStats measure_paced(Work&& work, double period_seconds, std::size_t warmup, std::size_t runs)
    {
        using Clock = std::chrono::steady_clock;
        const auto period = std::chrono::duration_cast<Clock::duration>(std::chrono::duration<double>(period_seconds));
        std::vector<double> seconds;
        seconds.reserve(runs);
        auto next = Clock::now();
        for (std::size_t i = 0; i < warmup + runs; ++i)
        {
            next += period;
            const auto before = Clock::now();
            work();
            const auto after = Clock::now();
            if (i >= warmup)
                seconds.push_back(std::chrono::duration<double>(after - before).count());
            while (Clock::now() < next) // the rest of the period, idle; sleeping would wake too late
                std::this_thread::yield();
        }
        return stats(seconds);
    }

    // the statistics of measured durations (seconds), sorted in place
    static CostStats stats(std::vector<double>& seconds)
    {
        CostStats result;
        result.runs = seconds.size();
        if (seconds.empty())
            return result;
        std::sort(seconds.begin(), seconds.end());
        result.median = quantile(seconds, 0.5);
        result.p99 = quantile(seconds, 0.99);
        result.mean = std::accumulate(seconds.begin(), seconds.end(), 0.0) / static_cast<double>(seconds.size());
        // the count of runs below the true median is binomial (n, 1/2): one sigma is sqrt(n) / 2 ranks, whatever the
        // law of the durations (they are skewed: a run is sometimes interrupted, never faster than the work)
        const double ranks = 0.5 * std::sqrt(static_cast<double>(seconds.size()));
        const double share = ranks / static_cast<double>(seconds.size());
        result.median_sigma = 0.5 * (quantile(seconds, std::min(1.0, 0.5 + share)) -
                                     quantile(seconds, std::max(0.0, 0.5 - share)));
        return result;
    }

private:
    // the `q` quantile of sorted values, between the two nearest ranks
    static double quantile(const std::vector<double>& sorted, double q)
    {
        const double at = q * static_cast<double>(sorted.size() - 1);
        const auto below = static_cast<std::size_t>(std::floor(at));
        const std::size_t above = std::min(below + 1, sorted.size() - 1);
        return sorted[below] + (sorted[above] - sorted[below]) * (at - static_cast<double>(below));
    }
};
} // namespace grms
