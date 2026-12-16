// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// A note an instrument plays while a part is composed, shown on the roll among its own (Anthony, 16/12/2026: the roll
// hears the others, whatever their sort): which instrument and whose, when in the card composed (quarter notes from
// its start) and how long a finger stays laid (0: struck and let ring), how hard, and its pitch (a MIDI note) only
// when its sort has one: a shaker's or a kick's notes have none.
#pragma once

#include <cstddef>
#include <optional>

namespace grms
{
struct GhostNote
{
    std::size_t instrument = 0;
    std::size_t player = 0;
    double beat = 0.0;
    double length = 0.0;
    double strength = 0.0; // 0..1, its MIDI velocity
    std::optional<double> pitch;

    bool operator==(const GhostNote&) const = default;
};
} // namespace grms
