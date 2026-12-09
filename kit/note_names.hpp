// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// Notes as musicians write them and as MIDI numbers them: "D3", "Bb3", "F#4" -> 50, 58, 66, and back; the frequency an
// equal-tempered note is tuned to.
#pragma once

#include <cmath>
#include <stdexcept>
#include <string>

#include "constants/music.hpp"

namespace grms::notes
{
// "D3", "Bb3", "F#4" -> 50, 58, 66, at compile time when the name is a constant (a misspelt note does not compile)
constexpr int midi_of_spelling(const char* name)
{
    constexpr int semitone[7] = {9, 11, 0, 2, 4, 5, 7}; // A B C D E F G
    if (name == nullptr || name[0] < 'A' || name[0] > 'G')
        throw std::invalid_argument("not a note name");
    int note = semitone[name[0] - 'A'];
    int i = 1;
    if (name[i] == '#')
        ++note, ++i;
    else if (name[i] == 'b')
        --note, ++i;
    const bool below_zero = name[i] == '-';
    if (below_zero)
        ++i;
    if (name[i] < '0' || name[i] > '9')
        throw std::invalid_argument("a note name ends with its octave");
    int octave = 0;
    for (; name[i] >= '0' && name[i] <= '9'; ++i)
        octave = 10 * octave + (name[i] - '0');
    if (name[i] != '\0')
        throw std::invalid_argument("not a note name");
    return note + 12 * ((below_zero ? -octave : octave) + 1);
}

inline int midi_of_name(const std::string& name)
{
    try
    {
        return midi_of_spelling(name.c_str());
    }
    catch (const std::invalid_argument&)
    {
        throw std::invalid_argument("not a note name: " + name);
    }
}

// a MIDI note's name as a musician writes it, in UTF-8, flats for the black keys: 58 -> "B♭3"
inline std::string name_of_midi(int midi)
{
    static const char* const names[12] = {"C", "D\xe2\x99\xad", "D", "E\xe2\x99\xad", "E", "F",
                                          "G\xe2\x99\xad", "G", "A\xe2\x99\xad", "A", "B\xe2\x99\xad", "B"};
    const int octave = midi / 12 - 1;
    return std::string(names[((midi % 12) + 12) % 12]) + std::to_string(octave);
}

// a note as a scale spells it, written as a musician does, in UTF-8: "Bb3" -> "B♭3", "F#4" -> "F♯4"
inline std::string written_name(const std::string& spelled)
{
    if (spelled.size() > 1 && spelled[1] == 'b')
        return spelled.substr(0, 1) + "\xe2\x99\xad" + spelled.substr(2);
    if (spelled.size() > 1 && spelled[1] == '#')
        return spelled.substr(0, 1) + "\xe2\x99\xaf" + spelled.substr(2);
    return spelled;
}

// the frequency (Hz) of a MIDI note in equal temperament, A4 at concert pitch
inline double frequency(int note)
{
    return music::CONCERT_PITCH *
           std::pow(2.0, (note - music::CONCERT_PITCH_NOTE) / music::SEMITONES_PER_OCTAVE);
}
} // namespace grms::notes
