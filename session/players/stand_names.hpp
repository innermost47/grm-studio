// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// The names a player or an instrument is given until someone renames it: "Player 2", "Hand pan 3".
#pragma once

#include <cstddef>
#include <string>

#include "models/instrument_kind.hpp"

namespace grms
{
class StandNames
{
public:
    static std::string player(std::size_t index) { return "Player " + std::to_string(index + 1); }

    // the `index`-th instrument of its kind (from 0)
    static std::string instrument(const InstrumentKind& kind, std::size_t index)
    {
        return std::string(kind.name) + " " + std::to_string(index + 1);
    }
};
} // namespace grms
