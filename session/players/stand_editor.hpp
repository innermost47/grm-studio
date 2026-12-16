// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// What the players' cards change to who plays (Anthony, 16/12/2026), on what is composed (models/composition.hpp) so
// that each change is one step of the studio's history: a hand pan added to a player's stand when their body can
// play it with the rest (modules/players/stand_planner.hpp), installed beside what they have
// (session/players/stand_installer.hpp) and named after the others; a hand pan taken away (forgotten by every card,
// its parts with it) or given to another player (installed in their stand); a player added beside the last one,
// facing the same way, or taken away with their instruments (never the last one); a player moved, their stand
// following, or seated or standing, their stand installed again; players and instruments renamed.
#pragma once

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <string>
#include <vector>

#include "constants/angles.hpp"
#include "constants/body.hpp"
#include "constants/catalogue.hpp"
#include "models/admission.hpp"
#include "models/composition.hpp"
#include "models/stand_entry.hpp"
#include "models/stand_plan.hpp"
#include "models/vector3.hpp"
#include "modules/players/stand_planner.hpp"
#include "session/conductor/conductor_editor.hpp"
#include "session/players/stand_installer.hpp"
#include "session/players/stand_names.hpp"

namespace grms
{
class StandEditor
{
public:
    // whether `player`'s body can play one more `kind` with their stand in `c`
    static Admission admit(const Composition& c, std::size_t player, const InstrumentKind& kind)
    {
        std::vector<StandEntry> stand = stand_of(c, player);
        stand.push_back({&kind, false});
        const StandPlan plan = StandPlanner::plan(stand, c.players.at(player).hands.handedness);
        if (plan.refused)
            return {Admission::Refused::body, plan.refused->demand};
        const Player& p = c.players.at(player);
        if (!StandInstaller::reachable(p, kind, StandInstaller::install(p, kind, count_of(c, player)).pose))
            return {Admission::Refused::reach, 0};
        return {};
    }

    // a hand pan of `notes` added to `player`'s stand, installed beside what they have: its index, or none when their
    // body cannot play it with the rest
    static std::optional<std::size_t> add_hand_pan(Composition& c, std::size_t player, const std::vector<int>& notes)
    {
        if (!admit(c, player, catalogue::HAND_PAN).admitted())
            return std::nullopt;
        handpan::PlacedHandPan pan;
        pan.name = free_name(c);
        pan.settings.notes = notes;
        pan.player = player;
        c.hand_pans.push_back(pan);
        c.parts.emplace_back();
        install(c, c.hand_pans.size() - 1, count_of(c, player) - 1);
        return c.hand_pans.size() - 1;
    }

    // hand pan `instrument` taken away, and its parts; the cards forget it
    static void remove_hand_pan(Composition& c, std::size_t instrument)
    {
        if (instrument >= c.hand_pans.size())
            return;
        c.hand_pans.erase(c.hand_pans.begin() + static_cast<std::ptrdiff_t>(instrument));
        if (instrument < c.parts.size())
            c.parts.erase(c.parts.begin() + static_cast<std::ptrdiff_t>(instrument));
        ConductorEditor::remove_instrument(c.conductor, instrument);
    }

    // hand pan `instrument` given to `player`, installed in their stand; false when their body cannot play it there
    static bool give_hand_pan(Composition& c, std::size_t instrument, std::size_t player)
    {
        if (instrument >= c.hand_pans.size() || player >= c.players.size())
            return false;
        if (c.hand_pans[instrument].player == player)
            return true;
        if (!admit(c, player, catalogue::HAND_PAN).admitted())
            return false;
        const std::size_t slot = count_of(c, player);
        c.hand_pans[instrument].player = player;
        install(c, instrument, slot);
        return true;
    }

    // a player added beside the last one (on their left, else their right), facing the same way, seated: their index
    static std::size_t add_player(Composition& c, const Vector3& room)
    {
        Player player;
        player.name = StandNames::player(c.players.size());
        player.place = beside(c.players.back().place, room);
        c.players.push_back(player);
        return c.players.size() - 1;
    }

    // `player` taken away with their instruments; false for the last one (someone plays)
    static bool remove_player(Composition& c, std::size_t player)
    {
        if (c.players.size() <= 1 || player >= c.players.size())
            return false;
        for (std::size_t i = c.hand_pans.size(); i > 0; --i)
            if (c.hand_pans[i - 1].player == player)
                remove_hand_pan(c, i - 1);
        c.players.erase(c.players.begin() + static_cast<std::ptrdiff_t>(player));
        for (handpan::PlacedHandPan& pan : c.hand_pans)
            if (pan.player > player)
                --pan.player;
        return true;
    }

    // `player` moved to `place`, their stand following
    static void move_player(Composition& c, std::size_t player, const Pose& place)
    {
        Player& moved = c.players.at(player);
        for (handpan::PlacedHandPan& pan : c.hand_pans)
            if (pan.player == player)
                pan.pose = StandInstaller::follow(moved.place, place, pan.pose);
        moved.place = place;
    }

    // hand pan `instrument`, on a stand, raised or lowered to `height` (m); whether it was: not on the lap (it follows
    // the body), nor under the floor, nor out of its player's reach
    static bool set_height(Composition& c, std::size_t instrument, double height)
    {
        handpan::PlacedHandPan& pan = c.hand_pans.at(instrument);
        if (pan.settings.on_lap || height < catalogue::HAND_PAN.installation.half_height)
            return false;
        Pose raised = pan.pose;
        raised.position.z = height;
        if (!StandInstaller::reachable(c.players.at(pan.player), catalogue::HAND_PAN, raised))
            return false;
        pan.pose = raised;
        return true;
    }

    // whether `a` and `b` have the same players playing the same instruments, only standing elsewhere
    static bool only_moved(const Composition& a, const Composition& b)
    {
        if (a.players.size() != b.players.size() || a.hand_pans.size() != b.hand_pans.size())
            return false;
        for (std::size_t p = 0; p < a.players.size(); ++p)
        {
            Player same = b.players[p];
            same.place = a.players[p].place;
            if (!(same == a.players[p]))
                return false;
        }
        for (std::size_t i = 0; i < a.hand_pans.size(); ++i)
        {
            handpan::PlacedHandPan same = b.hand_pans[i];
            same.pose = a.hand_pans[i].pose;
            same.parts = a.hand_pans[i].parts;
            if (!(same == a.hand_pans[i]))
                return false;
        }
        return true;
    }

    // `player` seated or standing, their stand installed again for it
    static void set_posture(Composition& c, std::size_t player, Posture posture)
    {
        c.players.at(player).posture = posture;
        std::size_t slot = 0;
        for (std::size_t i = 0; i < c.hand_pans.size(); ++i)
            if (c.hand_pans[i].player == player)
                install(c, i, slot++);
    }

    static void rename_player(Composition& c, std::size_t player, const std::string& name)
    {
        c.players.at(player).name = name;
    }

    static void rename_hand_pan(Composition& c, std::size_t instrument, const std::string& name)
    {
        c.hand_pans.at(instrument).name = name;
    }

private:
    // `player`'s stand, in the project's order
    static std::vector<StandEntry> stand_of(const Composition& c, std::size_t player)
    {
        std::vector<StandEntry> stand;
        for (const handpan::PlacedHandPan& pan : c.hand_pans)
            if (pan.player == player)
                stand.push_back({&catalogue::HAND_PAN, false});
        return stand;
    }

    static std::size_t count_of(const Composition& c, std::size_t player)
    {
        return static_cast<std::size_t>(std::ranges::count(c.hand_pans, player, &handpan::PlacedHandPan::player));
    }

    // hand pan `instrument` installed as its player's `slot`-th at its place of their body
    static void install(Composition& c, std::size_t instrument, std::size_t slot)
    {
        handpan::PlacedHandPan& pan = c.hand_pans[instrument];
        const Installed installed = StandInstaller::install(c.players.at(pan.player), catalogue::HAND_PAN, slot);
        pan.pose = installed.pose;
        pan.settings.on_lap = installed.on_body;
    }

    // "Hand pan N", N the first no instrument is named with
    static std::string free_name(const Composition& c)
    {
        for (std::size_t n = 0;; ++n)
        {
            const std::string name = StandNames::instrument(catalogue::HAND_PAN, n);
            if (std::ranges::none_of(c.hand_pans, [&](const handpan::PlacedHandPan& p) { return p.name == name; }))
                return name;
        }
    }

    // a place body::PLAYERS_APART from `last` on their left, else their right, facing the same way, half that from
    // the walls; the middle of the room if neither fits
    static Pose beside(const Pose& last, const Vector3& room)
    {
        const double yaw = last.yaw * angles::RADIANS_PER_DEGREE;
        const double margin = 0.5 * body::PLAYERS_APART;
        const auto inside = [&](const Vector3& p) {
            return p.x >= margin && p.x <= room.x - margin && p.y >= margin && p.y <= room.y - margin;
        };
        for (const double side : {1.0, -1.0})
        {
            const Vector3 at{last.position.x - side * body::PLAYERS_APART * std::sin(yaw),
                             last.position.y + side * body::PLAYERS_APART * std::cos(yaw), 0.0};
            if (inside(at))
                return {at, last.yaw};
        }
        return {{0.5 * room.x, 0.5 * room.y, 0.0}, last.yaw};
    }
};
} // namespace grms
