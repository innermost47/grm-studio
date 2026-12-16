// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// An air column as a sum of its free modes, ready to be played in time: what the lips meet (its input impedance,
// Pa s/m3) and what leaves its open end for each unit of flow entering (its transfer), over one band.
#pragma once

#include "models/modal_response.hpp"

namespace grms
{
struct BoreResponse
{
    ModalResponse input;
    ModalResponse radiated;
    double lowest = 0.0;  // Hz, the band the sums were fitted over
    double highest = 0.0; // Hz
};
} // namespace grms
