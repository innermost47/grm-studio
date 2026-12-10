// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// A note played live, as MIDI gives it (session/audio_graph.hpp): which instrument, at which sample of the next block,
// which note, how hard (a velocity of 0 lifts it).
#pragma once

#include <cstddef>

namespace grms
{
struct NoteEvent
{
    std::size_t instrument = 0;
    int offset = 0; // samples into the block it is played in
    int note = 0;   // MIDI
    int velocity = 0; // MIDI, 0 a note off

    bool operator==(const NoteEvent&) const = default;
};
} // namespace grms
