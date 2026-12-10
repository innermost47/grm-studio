// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// The time a piece of work takes on this machine, run after run: warmed up first (caches, branch predictors, the
// state the work leaves behind), then run until a time budget is spent (and at least a number of runs), each run timed
// on the steady clock. The median says what it typically costs, the 99th percentile what a deadline must allow.
#pragma once

#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstddef>
#include <numeric>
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
