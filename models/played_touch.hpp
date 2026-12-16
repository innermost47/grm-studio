// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once

#include <cstddef>
#include <cstdint>
#include <optional>

#include "models/hand.hpp"
#include "models/touch_kind.hpp"
#include "models/touch_point.hpp"

namespace grms
{
// what a player's hand did on an instrument, as the player played it (session/instrument_player.hpp): what the
// interface shows of a note on its body. A muted note is a strike and its finger laid where it struck, a harmonic a
// strike and the other hand's finger laid on the field; a gesture the player could not play is told refused.
struct PlayedTouch
{
    std::size_t instrument = 0;              // the graph's voice
    std::int64_t sample = 0;                 // on the session's clock
    int note = 0;                            // the body tuned to it (a hand pan's field)
    TouchKind kind = TouchKind::strike;      // strike, rest (a finger laid, or sliding to its place), lift
    int velocity = 0;                        // MIDI: a strike's, as its hand struck it
    TouchPoint point{};                      // where on the body, in its extent
    std::optional<Hand> hand = std::nullopt; // none: a gesture refused before a hand took it
    double force = 0.0;                      // N: a laid finger's
    bool refused = false;                    // nothing sounded: the player could not play it

    bool operator==(const PlayedTouch&) const = default;
};
} // namespace grms
