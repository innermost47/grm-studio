// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once

#include <vector>

#include "models/air_coupling.hpp"

namespace grms
{
// every pair of modes the room's air couples between its instruments, made on the message thread, read on the audio
// thread (session/sympathy/air_sympathy.hpp), for stretches of one length most of all (the graph's block)
struct SympathyDesign
{
    std::vector<AirCoupling> couplings;
    double stretch = 0.0; // s, the length each pair's exchange is worked out for (0: none)

    bool operator==(const SympathyDesign&) const = default;
};
} // namespace grms
