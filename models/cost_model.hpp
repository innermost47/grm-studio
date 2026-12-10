// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// What the audio thread spends on a scene, sample by sample, on one machine at one rate (scene/cost_network.hpp):
// the room's tail, each source (its delay line, its send), each path. Seconds per sample, with their spread.
#pragma once

#include "models/measured.hpp"

namespace grms
{
struct CostModel
{
    Measured tail{0.0, 0.0};
    Measured source{0.0, 0.0};
    Measured path{0.0, 0.0};

    bool operator==(const CostModel&) const = default;
};
} // namespace grms
