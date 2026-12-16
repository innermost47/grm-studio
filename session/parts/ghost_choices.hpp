// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// Which others an instrument's roll shows (Anthony, 16/12/2026): at first only those physically near its player (their
// own other instruments, and those within NEARBY of them), then as the composer ticks them, kept in the project with
// the instrument (handpan::PlacedHandPan::others, by instrument). How it is shown, not what is composed: no step of the
// undo. An instrument taken away is forgotten by every other.
#pragma once

#include <cmath>
#include <cstddef>
#include <vector>

#include "constants/session.hpp"
#include "models/ghost_choice.hpp"
#include "models/handpan/placed_hand_pan.hpp"
#include "models/player.hpp"

namespace grms
{
class GhostChoices
{
public:
    // whether the roll of `composed` shows `other`
    static bool shown(const std::vector<Player>& players, const std::vector<handpan::PlacedHandPan>& pans,
                      std::size_t composed, std::size_t other)
    {
        if (composed >= pans.size() || other >= pans.size() || other == composed)
            return false;
        const std::vector<GhostChoice>& others = pans[composed].others;
        const GhostChoice choice = other < others.size() ? others[other] : GhostChoice::nearby;
        if (choice != GhostChoice::nearby)
            return choice == GhostChoice::shown;
        return near(players, pans, composed, other);
    }

    // whether `other` stands near the player of `composed`: theirs, or within NEARBY of them on the floor
    static bool near(const std::vector<Player>& players, const std::vector<handpan::PlacedHandPan>& pans,
                     std::size_t composed, std::size_t other)
    {
        const handpan::PlacedHandPan& mine = pans.at(composed);
        if (pans.at(other).player == mine.player || mine.player >= players.size())
            return true;
        const Vector3& here = players[mine.player].place.position;
        const Vector3& there = pans[other].pose.position;
        return std::hypot(there.x - here.x, there.y - here.y) <= session::NEARBY;
    }

    // the roll of `composed` set to show `other` or not
    static void set(std::vector<handpan::PlacedHandPan>& pans, std::size_t composed, std::size_t other, bool shown)
    {
        if (composed >= pans.size() || other >= pans.size())
            return;
        std::vector<GhostChoice>& others = pans[composed].others;
        if (others.size() < pans.size())
            others.resize(pans.size(), GhostChoice::nearby);
        others[other] = shown ? GhostChoice::shown : GhostChoice::hidden;
    }

    // instrument `removed` taken away: every other's choice of it forgotten, the later ones moved down
    static void forget(std::vector<handpan::PlacedHandPan>& pans, std::size_t removed)
    {
        for (handpan::PlacedHandPan& pan : pans)
            if (removed < pan.others.size())
                pan.others.erase(pan.others.begin() + static_cast<std::ptrdiff_t>(removed));
    }
};
} // namespace grms
