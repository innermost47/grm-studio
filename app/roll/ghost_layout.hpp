// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// Where the notes of the others fall on the hand pan roll (Anthony, 16/12/2026: the roll hears the others), without
// JUCE. A note the hand pan composed has sits on its field's column; one it does not have gets a column of its own, a
// gap at its just place among the fields, as if the hand pan had it: the roll's columns laid out
// (app/roll/roll_layout.hpp) over the hand pan's notes and the others' together, the hand pan's keeping their order,
// the ding in the middle. A note without a pitch has no column: it is drawn across the whole roll at its time.
#pragma once

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <optional>
#include <vector>

#include "app/roll/roll_layout.hpp"
#include "models/ghost_note.hpp"
#include "models/hand.hpp"

namespace grms::ui
{
class GhostLayout
{
public:
    // the hand pan's `notes` (the ding first) and the pitches of `ghosts` it does not have, rising, after them
    static std::vector<int> pitches(const std::vector<int>& notes, const std::vector<GhostNote>& ghosts)
    {
        std::vector<int> absent;
        for (const GhostNote& ghost : ghosts)
            if (ghost.pitch)
            {
                const auto pitch = static_cast<int>(std::lround(*ghost.pitch));
                if (std::find(notes.begin(), notes.end(), pitch) == notes.end())
                    absent.push_back(pitch);
            }
        std::sort(absent.begin(), absent.end());
        absent.erase(std::unique(absent.begin(), absent.end()), absent.end());
        std::vector<int> all = notes;
        all.insert(all.end(), absent.begin(), absent.end());
        return all;
    }

    // the column of each of `pitches` (as pitches gives them), laid out as the roll lays a hand pan
    static std::vector<int> columns(const std::vector<int>& pitches, Handedness handedness)
    {
        return RollLayout::columns(pitches, handedness);
    }

    // the column of `ghost` among `pitches` and their `columns`, none for a note without a pitch
    static std::optional<int> column_of(const GhostNote& ghost, const std::vector<int>& pitches,
                                        const std::vector<int>& columns)
    {
        if (!ghost.pitch)
            return std::nullopt;
        const auto pitch = static_cast<int>(std::lround(*ghost.pitch));
        const auto at = std::find(pitches.begin(), pitches.end(), pitch);
        if (at == pitches.end())
            return std::nullopt;
        return columns[static_cast<std::size_t>(at - pitches.begin())];
    }

    // the step of the roll `beat` falls on, the composed part `steps` long of `step_beats` quarter notes each (the
    // card longer than the part: its later bars folded onto the part, which loops under them)
    static double step_of(double beat, double step_beats, int steps)
    {
        if (step_beats <= 0.0 || steps <= 0)
            return 0.0;
        return std::fmod(beat / step_beats, static_cast<double>(steps));
    }
};
} // namespace grms::ui
