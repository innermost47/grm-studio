// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// A player's vocal tract seen from just inside the lips, as the network of [F06] Fig. 2(d): series-resonant branches
// in parallel with the branch of the glottis (an inertance) and the lungs (a resistance).
#pragma once

#include <vector>

#include "models/tract_branch.hpp"

namespace grms
{
struct VocalTract
{
    std::vector<TractBranch> branches;
    double glottal_inertance; // Pa s2/m3
    double lung_resistance;   // Pa s/m3
};
} // namespace grms
