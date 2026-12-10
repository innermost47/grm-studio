// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// The cost network finds a known model again from scenes it measured exactly (the tail, a source, a path per sample),
// and predicts larger scenes with it. Where the costs follow the model, hidden_node finds nothing missing in the
// residuals of the larger scenes; where each path past the 64th costs more (a cache outgrown), it finds the node, the
// scenes costing more than predicted.
#include <cmath>
#include <cstddef>
#include <vector>

#include "discover.hpp"
#include "models/cost_case.hpp"
#include "models/cost_model.hpp"
#include "scene/cost_network.hpp"
#include "support/test_report.hpp"

using namespace grms;

namespace
{
constexpr double TAIL = 1.2e-6, SOURCE = 5e-9, PATH = 2.7e-8; // s per sample
constexpr double SPREAD = 0.01;                               // each median known to 1 %
constexpr std::size_t CACHE_PATHS = 64;                       // past them, each path costs CACHE_EXTRA more
constexpr double CACHE_EXTRA = 0.3;

CostCase measured(std::size_t sources, std::size_t paths, int block, bool cache)
{
    const std::size_t all = sources * paths;
    double per_sample = TAIL + static_cast<double>(sources) * SOURCE + static_cast<double>(all) * PATH;
    if (cache && all > CACHE_PATHS)
        per_sample += static_cast<double>(all - CACHE_PATHS) * PATH * CACHE_EXTRA;
    CostCase c{sources, paths, block, {}};
    c.cost.median = per_sample * block;
    c.cost.median_sigma = SPREAD * c.cost.median;
    c.cost.runs = 200;
    return c;
}

// the residuals of ten scenes larger than any measured, in sigmas
std::vector<double> larger_residuals(const CostModel& model, bool cache)
{
    std::vector<double> residuals;
    for (std::size_t sources = 1; sources <= 2; ++sources)
        for (std::size_t paths = 96; paths <= 224; paths += 32)
            residuals.push_back(CostNetwork::residual(model, measured(sources, paths, 128, cache)));
    return residuals;
}
} // namespace

int main()
{
    test::TestReport report("cost_network");
    const std::vector<CostCase> small{measured(0, 0, 128, false), measured(1, 1, 128, false),
                                      measured(1, 8, 128, false), measured(1, 32, 128, false),
                                      measured(2, 16, 128, false), measured(4, 8, 64, false),
                                      measured(1, 64, 256, false)};
    const CostModel model = CostNetwork::solve(small);
    report.expect_near(model.tail.value / TAIL, 1.0, 1e-6, "the tail's cost per sample is found again");
    report.expect_near(model.source.value / SOURCE, 1.0, 1e-4, "a source's cost per sample is found again");
    report.expect_near(model.path.value / PATH, 1.0, 1e-6, "a path's cost per sample is found again");
    report.expect(model.tail.spread > 0.0 && model.path.spread > 0.0 && std::isfinite(model.source.spread),
                  "each cost carries how well the measured scenes know it");

    const Measured big = CostNetwork::predict(model, 8, 64, 128);
    report.expect_near(big.value / (128.0 * (TAIL + 8 * SOURCE + 512 * PATH)), 1.0, 1e-6,
                       "a larger scene is predicted by the model");

    const grm::discover::HiddenNode linear = grm::discover::hidden_node(larger_residuals(model, false));
    report.expect(linear.rows == 10 && !linear.needed, "costs that follow the model: nothing is missing");
    const grm::discover::HiddenNode cache = grm::discover::hidden_node(larger_residuals(model, true));
    report.expect(cache.needed && cache.value > 0.0, "paths past a cache cost more: a node is missing, costing more");
    return report.finish();
}
