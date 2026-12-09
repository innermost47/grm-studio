// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once

#include <array>
#include <cstddef>

#include "constants/finger.hpp"

namespace grms
{
// the force of one strike on the body over its contact (modules/exciters/finger/pulp_impact.hpp): the mean force over
// each of finger::IMPACT_POINTS equal stretches of the contact
struct FingerImpact
{
    double duration = 0.0;   // s, from the first touch to the pulp leaving the body
    double peak_force = 0.0; // N, at the deepest point
    std::array<double, static_cast<std::size_t>(finger::IMPACT_POINTS)> force{}; // N
};
} // namespace grms
