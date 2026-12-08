// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// A network solved when the tests are built gives, bit for bit, what the same network gives when they run.
#include "solved_test_network.hpp"
#include "support/test_network.hpp"
#include "support/test_report.hpp"

using namespace grms;

int main()
{
    test::TestReport report("build_solver");
    const Measured f = test::solve_test_network();
    report.expect(f.value > 0.0 && f.spread > 0.0, "the test network solves");
    report.expect(solved::TEST_FREQUENCY.value == f.value && solved::TEST_FREQUENCY.spread == f.spread,
                  "a Measured solved at build time is exact");
    report.expect(solved::TEST_FREQUENCY_VALUE == f.value, "a double solved at build time is exact");
    report.expect(solved::TEST_FREQUENCY_BOUNDS[0] == f.low() && solved::TEST_FREQUENCY_BOUNDS[1] == f.high(),
                  "an array solved at build time is exact");
    static_assert(solved::TEST_FREQUENCY.value > 0.0, "the solved constants are usable at compile time");
    return report.finish();
}
