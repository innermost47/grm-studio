// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// The scales the handpan can be tuned to, as their makers publish them, the ding first (top fields only: the notes
// under the shell some makers add are left out). Every scale has nine notes, the ding and eight fields, each taken
// from a nine-note instrument (Anthony, 08/12/2026: the same everywhere). Scale names are makers' names, not music
// theory's, and a scale's notes vary a little from maker to maker: each is taken from one published instrument.
// Sources (01/12/2026):
//   D Kurd                  the most common handpan scale; Sela Harmony D Kurd, "D3 A3 Bb3 C4 D4 E4 F4 G4 A4"
//                           (guitarcenter.com, Sela Harmony Handpan D Kurd with Bag).
//   D Celtic minor (Amara)  Sela Harmony D Amara, "D3 A3 C4 D4 E4 F4 G4 A4 C5" (guitarcenter.com); Sound Sculpture,
//                           "the D-Celtic Minor scale (also known as D-Amara)" (sound-sculpture.de, Complete Guide to
//                           Handpan Scales): one scale, one entry (Anthony, 01/12/2026).
//   F Pygmy                 Meinl Sensory F Pygmy, "F3 / G3, Ab3, C4, Eb4, F4, G4, Ab4, C5" (and Db3, Eb3 under the
//                           shell) (scan.co.uk); X8 Drums F Low Pygmy, the same tones (guitarcenter.com).
//   D Hijaz                 Terre Moon II Hijaz D, "D3, A3, D4, D#4, F#4, G4, A4, C5, D5" (thomann.de), D#4 spelled
//                           Eb4 as the scale's minor second.
//   D Integral              MAG Instruments, "D Integral handpan scale: D/A Bb C D E F A C" (maginstruments.com,
//                           10 handpan scales - which one is right for you?, 08/07/2025): no octaves published, taken
//                           rising from D3. (Schlagwerk's eight-note HP8DI has the same notes without the high C.)
//   D Mixolydian            HaganeNote Mixolydian, "D/ A B D E F# G A B" (haganenote.com/store/mixolydian): hexatonic,
//                           "omitting the minor seventh to underline the role of the root note"; no octaves
//                           published, taken rising from D3. (PureSMusic's ten-note D3 Mixolydian keeps C4 and C5.)
//   C Aegean                Handpan C Aegean 9, "C | E G B C E F# G B" (miloscispokoj.pl/en/aegean-scale-handpan,
//                           found by Anthony, 01/12/2026): no octaves published, taken rising from C3.
#pragma once

#include <array>

#include "models/scale.hpp"

namespace grms::handpan
{
inline constexpr std::array<Scale, 7> SCALES{{
    {"D Kurd", 9, {"D3", "A3", "Bb3", "C4", "D4", "E4", "F4", "G4", "A4"}},
    {"D Celtic minor (Amara)", 9, {"D3", "A3", "C4", "D4", "E4", "F4", "G4", "A4", "C5"}},
    {"F Pygmy", 9, {"F3", "G3", "Ab3", "C4", "Eb4", "F4", "G4", "Ab4", "C5"}},
    {"D Hijaz", 9, {"D3", "A3", "D4", "Eb4", "F#4", "G4", "A4", "C5", "D5"}},
    {"D Integral", 9, {"D3", "A3", "Bb3", "C4", "D4", "E4", "F4", "A4", "C5"}},
    {"D Mixolydian", 9, {"D3", "A3", "B3", "D4", "E4", "F#4", "G4", "A4", "B4"}},
    {"C Aegean", 9, {"C3", "E3", "G3", "B3", "C4", "E4", "F#4", "G4", "B4"}},
}};
inline constexpr int SCALE_DEFAULT = 0; // D Kurd

// every scale: the ding and eight fields
inline constexpr int SCALE_NOTES = 9;
constexpr bool every_scale_has(int notes)
{
    for (const Scale& scale : SCALES)
        if (scale.count != notes)
            return false;
    return true;
}
static_assert(every_scale_has(SCALE_NOTES), "every scale has nine notes: the ding and eight fields");

// the notes a field may be tuned to in the studio: no range of a hand pan is published, so those the published scales
// above span, from the lowest of them to the highest (C3 to D5)
constexpr int scales_bound(bool highest)
{
    int bound = SCALES[0].note(0);
    for (const Scale& scale : SCALES)
        for (int i = 0; i < scale.count; ++i)
            bound = highest ? (scale.note(i) > bound ? scale.note(i) : bound) : (scale.note(i) < bound ? scale.note(i) : bound);
    return bound;
}
inline constexpr int NOTE_LOWEST = scales_bound(false);
inline constexpr int NOTE_HIGHEST = scales_bound(true);
static_assert(NOTE_LOWEST == 48 && NOTE_HIGHEST == 74, "the published scales span C3 to D5");

// D Kurd as MIDI notes, for what is measured or rendered on it (the sympathy probe, the tools, the tests)
inline constexpr std::array<int, SCALE_NOTES> D_KURD = notes_of<SCALE_NOTES>(SCALES[SCALE_DEFAULT]);
inline constexpr const char* D_KURD_NAME = SCALES[SCALE_DEFAULT].name;
} // namespace grms::handpan
