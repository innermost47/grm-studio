// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once

#include <array>
#include <cstddef>

#include "models/mode_coupling.hpp"

namespace grms
{
// the pairs of modes the audio thread exchanges, sized at compile time: the strongest `count` of them
template <std::size_t Capacity>
struct ModeCouplings
{
    int count = 0;
    std::array<ModeCoupling, Capacity> pairs{};
};
} // namespace grms
