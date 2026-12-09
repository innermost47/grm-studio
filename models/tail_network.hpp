// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// The feedback delay network that stands for a room's late reverberation, as the solver designs it
// (scene/room/tail_network_design.hpp): each line's delay and loss, each line's decay all-pass, the input diffusers.
// Until a design is applied, the network is silent.
#pragma once

#include <array>

#include "constants/room_tail.hpp"
#include "models/absorption_settings.hpp"

namespace grms
{
struct TailNetwork
{
    std::array<int, room_tail::LINES> line_lengths{};  // samples, distinct primes
    std::array<AbsorptionSettings, room_tail::LINES> losses{};
    std::array<int, room_tail::LINES> decay_lengths{}; // samples, distinct primes, none a line's
    std::array<AbsorptionSettings, room_tail::LINES> decay_losses{};
    std::array<double, room_tail::DIFFUSERS> diffuser_gains{};

    bool operator==(const TailNetwork&) const = default;
};
} // namespace grms
