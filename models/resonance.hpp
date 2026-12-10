// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once

#include <cstddef>

namespace grms
{
// a mode of an instrument as the air of the room meets it (session/sympathy/air_sympathy.hpp): at which of its
// radiating points, which of its oscillators (the instrument's own numbering), how it rings, the air it pushes per
// unit velocity, the mass it moves
struct Resonance
{
    std::size_t point = 0;
    std::size_t index = 0;
    double angular_frequency = 0.0; // rad/s
    double decay_rate = 0.0;        // 1/s
    double radiating_area = 0.0;    // m2
    double modal_mass = 0.0;        // kg

    bool operator==(const Resonance&) const = default;
};
} // namespace grms
