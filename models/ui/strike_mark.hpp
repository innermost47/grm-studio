// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// A strike as an instrument of the room shows it (app/room/touch_marks.hpp): where, how hard, by which hand, and how
// long ago; or a gesture its player refused.
#pragma once

#include <cstddef>
#include <optional>

#include "models/hand.hpp"
#include "models/touch_point.hpp"

namespace grms::ui
{
struct StrikeMark
{
    std::size_t instrument = 0;
    int note = 0;
    TouchPoint point{};
    int velocity = 0;
    std::optional<Hand> hand = std::nullopt;
    bool refused = false;
    double age = 0.0; // s
};
} // namespace grms::ui
