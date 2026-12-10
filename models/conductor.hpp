// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once

#include <vector>

#include "models/section.hpp"

namespace grms
{
// the piece as a rehearsal sheet: its sections one after the other (GRM Hand Pan's arrangement, for every
// instrument); looped, the sections selected (or the whole piece) played over and over
struct Conductor
{
    std::vector<Section> sections;
    bool loop = false;
    int selected_first = -1, selected_last = -1; // inclusive; -1: none

    bool operator==(const Conductor&) const = default;
};
} // namespace grms
