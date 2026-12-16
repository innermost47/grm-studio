// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// The makers' scale a hand pan's notes are (constants/handpan/scales.hpp), if any; the one a step before or after it
// (a scale changed in place, with the arrows or the wheel).
#pragma once

#include <cstddef>
#include <optional>
#include <string>
#include <vector>

#include "constants/handpan/scales.hpp"

namespace grms::handpan
{
class ScaleFinder
{
public:
    // its place in SCALES, or none for notes no maker's scale has
    static std::optional<std::size_t> index(const std::vector<int>& notes)
    {
        for (std::size_t s = 0; s < SCALES.size(); ++s)
            if (SCALES[s].notes() == notes)
                return s;
        return std::nullopt;
    }

    // its name, or empty for notes no maker's scale has
    static std::string name(const std::vector<int>& notes)
    {
        const std::optional<std::size_t> found = index(notes);
        return found ? std::string(SCALES[*found].name) : std::string();
    }

    // the notes of the scale `step` places after `notes`' own (-1: the one before), round the list; from notes no
    // scale has, the first (a step on) or the last (a step back). Only a scale of as many notes: the instrument keeps
    // its fields. None when no other scale has as many.
    static std::optional<std::vector<int>> stepped(const std::vector<int>& notes, int step)
    {
        const auto count = static_cast<int>(SCALES.size());
        const int direction = step < 0 ? -1 : 1;
        const std::optional<std::size_t> now = index(notes);
        int at = now ? static_cast<int>(*now) : (direction > 0 ? -1 : count);
        for (int tried = 0; tried < count; ++tried)
        {
            at = ((at + direction) % count + count) % count;
            std::vector<int> next = SCALES[static_cast<std::size_t>(at)].notes();
            if (next.size() == notes.size() && next != notes)
                return next;
        }
        return std::nullopt;
    }
};
} // namespace grms::handpan
