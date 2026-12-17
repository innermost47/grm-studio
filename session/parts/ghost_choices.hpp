// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// Which others an instrument's roll shows (Anthony, 16/12/2026): at first only those physically near its player (their
// own other instruments, and those within NEARBY of them), then as the composer ticks them, kept in the project with
// the instrument (PlacedInstrument::others, by instrument). How it is shown, not what is composed: no step of the
// undo. An instrument taken away is forgotten by every other.
#pragma once

#include <cmath>
#include <cstddef>
#include <vector>

#include "constants/session.hpp"
#include "models/ghost_choice.hpp"
#include "models/placed_instrument.hpp"
#include "models/player.hpp"

namespace grms
{
class GhostChoices
{
public:
    // whether the roll of `composed` shows `other`
    static bool shown(const std::vector<Player>& players, const std::vector<PlacedInstrument>& instruments,
                      std::size_t composed, std::size_t other)
    {
        if (composed >= instruments.size() || other >= instruments.size() || other == composed)
            return false;
        const std::vector<GhostChoice>& others = instruments[composed].others;
        const GhostChoice choice = other < others.size() ? others[other] : GhostChoice::nearby;
        if (choice != GhostChoice::nearby)
            return choice == GhostChoice::shown;
        return near(players, instruments, composed, other);
    }

    // whether `other` stands near the player of `composed`: theirs, or within NEARBY of them on the floor
    static bool near(const std::vector<Player>& players, const std::vector<PlacedInstrument>& instruments,
                     std::size_t composed, std::size_t other)
    {
        const PlacedInstrument& mine = instruments.at(composed);
        if (instruments.at(other).player == mine.player || mine.player >= players.size())
            return true;
        const Vector3& here = players[mine.player].place.position;
        const Vector3& there = instruments[other].pose.position;
        return std::hypot(there.x - here.x, there.y - here.y) <= session::NEARBY;
    }

    // the roll of `composed` set to show `other` or not
    static void set(std::vector<PlacedInstrument>& instruments, std::size_t composed, std::size_t other, bool shown)
    {
        if (composed >= instruments.size() || other >= instruments.size())
            return;
        std::vector<GhostChoice>& others = instruments[composed].others;
        if (others.size() < instruments.size())
            others.resize(instruments.size(), GhostChoice::nearby);
        others[other] = shown ? GhostChoice::shown : GhostChoice::hidden;
    }

    // instrument `removed` taken away: every other's choice of it forgotten, the later ones moved down
    static void forget(std::vector<PlacedInstrument>& instruments, std::size_t removed)
    {
        for (PlacedInstrument& instrument : instruments)
            if (removed < instrument.others.size())
                instrument.others.erase(instrument.others.begin() + static_cast<std::ptrdiff_t>(removed));
    }
};
} // namespace grms
