// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once

#include "models/handpan/settings.hpp"

namespace grms::handpan
{
// what the solver worker is asked for: the player's settings at the host's sample rate
struct SolveRequest
{
    Settings settings;
    double sample_rate = 0.0;

    bool operator==(const SolveRequest&) const = default;
};
} // namespace grms::handpan
