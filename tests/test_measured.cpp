// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// A Measured and the GRM agree on units: a sourced value given to a network comes back with its value and its spread.
#include <cmath>

#include "grm.hpp"
#include "kit/network.hpp"
#include "models/measured.hpp"
#include "support/test_report.hpp"

using namespace grms;

namespace
{
constexpr Measured SOURCE{210.0e9, 0.025};

void check_bounds(test::TestReport& report)
{
    static_assert(SOURCE.low() < SOURCE.value && SOURCE.value < SOURCE.high(), "a Measured is usable at compile time");
    report.expect_near(SOURCE.low(), 204.75e9, 1e-12, "low is the value minus its spread");
    report.expect_near(SOURCE.high(), 215.25e9, 1e-12, "high is the value plus its spread");
    report.expect_near(SOURCE.sigma_dex() * std::log(10.0), SOURCE.spread, 1e-12,
                       "the sigma in dex is the relative spread over ln 10");
}

void check_round_trip(test::TestReport& report)
{
    // a single node measured alone: the solve must give back exactly what it was given
    grm::Network net;
    net.add_node("E", 1.0);
    const auto result = net.solve({{"E", network::measurement(SOURCE)}});
    const Measured back = network::measured(result, net, "E");
    report.expect(result.converged, "the network converges");
    report.expect_near(back.value, SOURCE.value, 1e-9, "the value comes back");
    report.expect_near(back.spread, SOURCE.spread, 1e-6, "the relative spread comes back");
}

void check_propagation(test::TestReport& report)
{
    // y = x^2: the relative spread of y is twice the one of x (to first order)
    grm::Network net;
    net.add_node("x", 1.0);
    net.add_node("y", 1.0);
    net.add_log("square", {{"y", 1}, {"x", -2}}, 0.0, 1e-9);
    const auto result = net.solve({{"x", network::measurement({3.0, 0.01})}});
    const Measured y = network::measured(result, net, "y");
    report.expect_near(y.value, 9.0, 1e-9, "the relation gives the value");
    report.expect_near(y.spread, 0.02, 1e-3, "the spread propagates through the relation");
}

void check_between(test::TestReport& report)
{
    const auto m = network::between(2.0, 8.0);
    report.expect_near(m.value, 4.0, 1e-12, "between: the geometric mean of the bounds");
    report.expect_near(m.sigma_dex, std::log10(2.0), 1e-12, "between: each bound one sigma away, in dex");
    const auto swapped = network::between(8.0, 2.0);
    report.expect_near(swapped.sigma_dex, m.sigma_dex, 1e-12, "between: the order of the bounds does not matter");
}
} // namespace

int main()
{
    test::TestReport report("measured");
    check_bounds(report);
    check_round_trip(report);
    check_propagation(report);
    check_between(report);
    return report.finish();
}
