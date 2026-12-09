// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once

#include <array>
#include <cstddef>
#include <stdexcept>
#include <vector>

#include "constants/music.hpp"
#include "kit/note_names.hpp"

namespace grms
{
// a scale as its makers publish it: its name and its notes as they spell them ("Bb3", "F#4"). The spelling is the
// one source: the MIDI notes are read from it, at compile time when the scale is a constant
struct Scale
{
    const char* name;
    int count; // notes
    std::array<const char*, music::MAX_SCALE_NOTES> spelled; // the first `count`, as published

    constexpr int note(int i) const { return notes::midi_of_spelling(spelled[static_cast<std::size_t>(i)]); }

    std::vector<int> notes() const
    {
        std::vector<int> midi;
        for (int i = 0; i < count; ++i)
            midi.push_back(note(i));
        return midi;
    }
};

// the MIDI notes of a scale of N notes, at compile time
template <int N>
constexpr std::array<int, N> notes_of(const Scale& scale)
{
    if (scale.count != N)
        throw std::invalid_argument("the scale has another number of notes");
    std::array<int, N> midi{};
    for (int i = 0; i < N; ++i)
        midi[static_cast<std::size_t>(i)] = scale.note(i);
    return midi;
}
} // namespace grms
