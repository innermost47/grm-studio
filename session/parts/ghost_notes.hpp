// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// The notes an instrument plays in a card, as the roll shows them under the part composed (models/ghost_note.hpp),
// read from the gestures the studio plays (session/conductor/song_compiler.hpp, section_once): whatever its sort, an
// instrument says what it plays by its gestures, so every sort is heard on every roll. Each strike or finger laid a
// note, as long as its finger stays (until the lift of the same hit), its pitch kept only when the sort has one.
#pragma once

#include <cstddef>
#include <vector>

#include "constants/midi.hpp"
#include "models/compiled_part.hpp"
#include "models/ghost_note.hpp"

namespace grms
{
class GhostNotes
{
public:
    // the notes of `song` (instrument `instrument`, played by `player`; `pitched`: its sort has a pitch), by beat
    static std::vector<GhostNote> of(const CompiledPart& song, std::size_t instrument, std::size_t player, bool pitched)
    {
        std::vector<GhostNote> notes;
        const std::vector<PartGesture>& gestures = song.gestures;
        for (std::size_t g = 0; g < gestures.size(); ++g)
        {
            const PartGesture& played = gestures[g];
            if (played.gesture.kind != TouchKind::strike && played.gesture.kind != TouchKind::rest)
                continue;
            GhostNote note{instrument, player, played.beat, 0.0,
                           static_cast<double>(played.gesture.velocity) / (midi::VELOCITIES - 1), std::nullopt};
            if (pitched)
                note.pitch = static_cast<double>(played.gesture.note);
            if (played.gesture.held)
                note.length = lift_of(gestures, played) - played.beat;
            notes.push_back(note);
        }
        return notes;
    }

private:
    // when the finger `laid` lays is lifted: its hit's first lift from then on (its own beat when none comes)
    static double lift_of(const std::vector<PartGesture>& gestures, const PartGesture& laid)
    {
        double lifted = -1.0;
        for (const PartGesture& g : gestures)
            if (g.gesture.kind == TouchKind::lift && g.hit == laid.hit && g.beat >= laid.beat &&
                (lifted < 0.0 || g.beat < lifted))
                lifted = g.beat;
        return lifted < 0.0 ? laid.beat : lifted;
    }
};
} // namespace grms
