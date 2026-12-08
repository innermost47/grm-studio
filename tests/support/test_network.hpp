// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// A small network solved twice by the tests: once by a tool when the tests are built, once when they run.
#pragma once

#include "grm.hpp"
#include "kit/network.hpp"
#include "models/measured.hpp"

namespace grms::test
{
// a plate's frequency scales with its thickness over the square of its size: f = k h / L^2
inline Measured solve_test_network()
{
    grm::Network net;
    net.add_node("k", 1.0);
    net.add_node("h", 1.0);
    net.add_node("L", 1.0);
    net.add_node("f", 100.0);
    net.add_log("plate", {{"f", 1}, {"k", -1}, {"h", -1}, {"L", 2}}, 0.0, 1e-9);
    const auto result = net.solve({{"k", network::measurement({2.9e5, 0.02})},
                                   {"h", network::measurement({0.93e-3, 0.0215})},
                                   {"L", network::between(0.08, 0.12)}});
    return network::measured(result, net, "f");
}
} // namespace grms::test
