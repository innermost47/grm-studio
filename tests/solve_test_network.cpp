// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// Run by the build of the tests: solves the test network and writes it as a header (test_build_solver).
#include <array>

#include "kit/header_tool.hpp"
#include "support/test_network.hpp"

int main(int argc, char** argv)
{
    return grms::run_header_tool(argc, argv,
                                 grms::GeneratedHeader("solve_test_network", "the network of tests/support/test_network.hpp",
                                                       "grms::solved"),
                                 [](grms::GeneratedHeader& header) {
                                     const grms::Measured f = grms::test::solve_test_network();
                                     header.add("TEST_FREQUENCY", f, "Hz, value and spread");
                                     header.add("TEST_FREQUENCY_VALUE", f.value, "Hz");
                                     const std::array<double, 2> bounds{f.low(), f.high()};
                                     header.add("TEST_FREQUENCY_BOUNDS", bounds, "Hz, low and high");
                                 });
}
