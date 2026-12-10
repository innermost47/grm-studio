// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// A gesture of a player on an instrument, for the audio thread (session/audio_graph.hpp): which instrument, at which
// sample of the next block, what is done (a strike, a finger laid, lifted, the expression changed), where on the body
// touched, which note (the body tuned to it), how hard, and by which hand. Played live (a key, a click, MIDI) or by a
// part. The player's expression, a keyboard's two wheels, is each instrument's own technique (the hand pan: its
// harmonics and its muted notes, instruments/handpan/handpan_player.hpp).
#pragma once

#include <cstddef>

#include "models/hand.hpp"
#include "models/touch_kind.hpp"
#include "models/touch_point.hpp"

namespace grms
{
// a gesture for whichever of its player's instruments has its note (the keyboard's): the player chooses
inline constexpr std::size_t ANY_INSTRUMENT = static_cast<std::size_t>(-1);

struct Gesture
{
    std::size_t instrument = 0; // or ANY_INSTRUMENT, for `player`
    int offset = 0;   // samples into the block it is played in
    int note = 0;     // MIDI: the body tuned to it
    int velocity = 0; // MIDI, 1-127: a strike's
    TouchKind kind = TouchKind::strike;
    TouchPoint point{};
    HandChoice hand = HandChoice::automatic;
    double bend = 0.0;  // -1..1, 0 at rest: a pitch wheel
    double press = 0.0; // 0..1, 0 at rest: a modulation wheel
    bool held = false;  // a lift follows (a key held down): until then the expression reaches the note
    std::size_t player = 0; // whose instruments, for ANY_INSTRUMENT

    bool operator==(const Gesture&) const = default;
};
} // namespace grms
