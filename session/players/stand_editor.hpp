// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// What the players' cards change to who plays (Anthony, 16/12/2026), on what is composed (models/composition.hpp) so
// that each change is one step of the studio's history: an instrument of any kind added to a player's stand when their
// body can play it with the rest (modules/players/stand_planner.hpp), installed beside what they have
// (session/players/stand_installer.hpp) as its kind installs, and named after the others; an instrument taken away
// (forgotten by every card, its parts with it) or given to another player (installed in their stand); a player added
// beside the last one, facing the same way, or taken away with their instruments (never the last one); a player
// moved, their stand following, or seated or standing, their stand installed again; players and instruments renamed.
#pragma once

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <string>
#include <variant>
#include <vector>

#include "constants/angles.hpp"
#include "constants/body.hpp"
#include "constants/catalogue.hpp"
#include "models/admission.hpp"
#include "models/composition.hpp"
#include "models/didgeridoo/bore_design.hpp"
#include "models/didgeridoo/bore_wall.hpp"
#include "models/didgeridoo/didgeridoo_body.hpp"
#include "models/height_range.hpp"
#include "models/stand_entry.hpp"
#include "models/stand_plan.hpp"
#include "models/vector3.hpp"
#include "modules/instruments/instrument_bodies.hpp"
#include "modules/players/stand_planner.hpp"
#include "session/conductor/conductor_editor.hpp"
#include "session/parts/ghost_choices.hpp"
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
        const std::size_t slot = slot_of(c, player, kind, c.instruments.size());
        if (!StandInstaller::reachable(p, kind, StandInstaller::install(p, kind, slot).pose))
            return {Admission::Refused::reach, 0};
        return {};
    }

    // an instrument that is `body` added to `player`'s stand, installed beside what they have: its index, or none when
    // their body cannot play it with the rest
    static std::optional<std::size_t> add(Composition& c, std::size_t player, InstrumentBody body)
    {
        const InstrumentKind& kind = InstrumentBodies::kind(body);
        if (!admit(c, player, kind).admitted())
            return std::nullopt;
        PlacedInstrument added;
        added.name = free_name(c, kind);
        added.body = std::move(body);
        added.player = player;
        c.instruments.push_back(std::move(added));
        install(c, c.instruments.size() - 1, slot_of(c, player, kind, c.instruments.size() - 1));
        return c.instruments.size() - 1;
    }

    // instrument `instrument` taken away, and its parts; the cards forget it
    static void remove(Composition& c, std::size_t instrument)
    {
        if (instrument >= c.instruments.size())
            return;
        c.instruments.erase(c.instruments.begin() + static_cast<std::ptrdiff_t>(instrument));
        ConductorEditor::remove_instrument(c.conductor, instrument);
        GhostChoices::forget(c.instruments, instrument);
    }

    // instrument `instrument` given to `player`, installed in their stand; false when their body cannot play it there
    static bool give(Composition& c, std::size_t instrument, std::size_t player)
    {
        if (instrument >= c.instruments.size() || player >= c.players.size())
            return false;
        if (c.instruments[instrument].player == player)
            return true;
        if (!admit(c, player, InstrumentBodies::kind(c.instruments[instrument].body)).admitted())
            return false;
        const std::size_t slot =
            slot_of(c, player, InstrumentBodies::kind(c.instruments[instrument].body), c.instruments.size());
        c.instruments[instrument].player = player;
        install(c, instrument, slot);
        return true;
    }

    // didgeridoo `instrument`'s bore made `design` (held within what was measured: instruments/didgeridoo/
    // bore_holder.hpp), its wall `wall` gnawed from tree `tree`, installed again at its player's lips (its slope, its
    // stand follow its length); false when it is not a didgeridoo or nothing changes
    static bool set_bore(Composition& c, std::size_t instrument, const didgeridoo::BoreDesign& design,
                         didgeridoo::BoreWall wall, std::uint64_t tree)
    {
        auto* didgeridoo =
            instrument < c.instruments.size() ? std::get_if<didgeridoo::DidgeridooBody>(&c.instruments[instrument].body)
                                              : nullptr;
        if (didgeridoo == nullptr ||
            (didgeridoo->design == design && didgeridoo->wall == wall && didgeridoo->tree == tree))
            return false;
        didgeridoo->design = design;
        didgeridoo->wall = wall;
        didgeridoo->tree = tree;
        const std::size_t player = c.instruments[instrument].player;
        install(c, instrument, slot_of(c, player, InstrumentBodies::kind(c.instruments[instrument].body), instrument));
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
        for (std::size_t i = c.instruments.size(); i > 0; --i)
            if (c.instruments[i - 1].player == player)
                remove(c, i - 1);
        c.players.erase(c.players.begin() + static_cast<std::ptrdiff_t>(player));
        for (PlacedInstrument& instrument : c.instruments)
            if (instrument.player > player)
                --instrument.player;
        return true;
    }

    // `player` moved to `place`, their stand following
    static void move_player(Composition& c, std::size_t player, const Pose& place)
    {
        Player& moved = c.players.at(player);
        for (PlacedInstrument& instrument : c.instruments)
            if (instrument.player == player)
                instrument.pose = StandInstaller::follow(moved.place, place, instrument.pose);
        moved.place = place;
    }

    // instrument `instrument`, on a stand, raised or lowered to `height` (m), or as near to it as a human plays it
    // (StandInstaller::comfortable); whether it moved: not on the body (it follows it), nor out of its player's reach
    static bool set_height(Composition& c, std::size_t instrument, double height)
    {
        const PlacedInstrument& placed = c.instruments.at(instrument);
        return !InstrumentBodies::on_body(placed.body) &&
               raise_all(c, {instrument}, height - placed.pose.position.z) != 0.0;
    }

    // the instruments of `player`'s stand that stand on a stand (not on the body) raised together by `rise` (m), as
    // near to it as every one of them allows (StandInstaller::comfortable): the rise made (0: none)
    static double raise_stand(Composition& c, std::size_t player, double rise)
    {
        std::vector<std::size_t> raised;
        for (std::size_t i = 0; i < c.instruments.size(); ++i)
            if (c.instruments[i].player == player && !InstrumentBodies::on_body(c.instruments[i].body))
                raised.push_back(i);
        return raise_all(c, raised, rise);
    }

    // the heights instrument `instrument` may stand at, for its player
    static HeightRange heights(const Composition& c, std::size_t instrument)
    {
        const PlacedInstrument& placed = c.instruments.at(instrument);
        return StandInstaller::comfortable(InstrumentBodies::kind(placed.body), c.players.at(placed.player).posture);
    }

    // whether `a` and `b` have the same players playing the same instruments, standing where they stand (only what is
    // composed for them may differ)
    static bool same_stand(const Composition& a, const Composition& b)
    {
        if (a.players != b.players || a.instruments.size() != b.instruments.size())
            return false;
        for (std::size_t i = 0; i < a.instruments.size(); ++i)
        {
            PlacedInstrument same = b.instruments[i];
            same.body = a.instruments[i].body;
            if (!(same == a.instruments[i]) ||
                !InstrumentBodies::same_build(a.instruments[i].body, b.instruments[i].body))
                return false;
        }
        return true;
    }

    // whether `a` and `b` have the same players playing the same instruments, only standing elsewhere
    static bool only_moved(const Composition& a, const Composition& b)
    {
        if (a.players.size() != b.players.size() || a.instruments.size() != b.instruments.size())
            return false;
        for (std::size_t p = 0; p < a.players.size(); ++p)
        {
            Player same = b.players[p];
            same.place = a.players[p].place;
            if (!(same == a.players[p]))
                return false;
        }
        for (std::size_t i = 0; i < a.instruments.size(); ++i)
        {
            PlacedInstrument same = b.instruments[i];
            same.pose = a.instruments[i].pose;
            same.body = a.instruments[i].body;
            if (!(same == a.instruments[i]) ||
                !InstrumentBodies::same_build(a.instruments[i].body, b.instruments[i].body))
                return false;
        }
        return true;
    }

    // `player` seated or standing, their stand installed again for it
    static void set_posture(Composition& c, std::size_t player, Posture posture)
    {
        c.players.at(player).posture = posture;
        for (std::size_t i = 0; i < c.instruments.size(); ++i)
            if (c.instruments[i].player == player)
                install(c, i, slot_of(c, player, InstrumentBodies::kind(c.instruments[i].body), i));
    }

    static void rename_player(Composition& c, std::size_t player, const std::string& name)
    {
        c.players.at(player).name = name;
    }

    static void rename(Composition& c, std::size_t instrument, const std::string& name)
    {
        c.instruments.at(instrument).name = name;
    }

private:
    // `player`'s stand, in the project's order
    static std::vector<StandEntry> stand_of(const Composition& c, std::size_t player)
    {
        std::vector<StandEntry> stand;
        for (const PlacedInstrument& instrument : c.instruments)
            if (instrument.player == player)
                stand.push_back(
                    {&InstrumentBodies::kind(instrument.body), InstrumentBodies::supported(instrument.body)});
        return stand;
    }

    // where an instrument of `kind` stands among `player`'s instruments before `end` at the same place of their body
    // (a didgeridoo at the lips beside a hand pan on the lap: the first of its place)
    static std::size_t slot_of(const Composition& c, std::size_t player, const InstrumentKind& kind, std::size_t end)
    {
        const Posture posture = c.players.at(player).posture;
        const BodyPlace place = StandInstaller::place_of(kind, posture);
        std::size_t slot = 0;
        for (std::size_t i = 0; i < end && i < c.instruments.size(); ++i)
            slot += c.instruments[i].player == player &&
                            StandInstaller::place_of(InstrumentBodies::kind(c.instruments[i].body), posture) == place
                        ? 1
                        : 0;
        return slot;
    }

    // instruments `raised` raised together by `rise`, held so that each stays within its heights; not at all when one
    // would then be out of its player's reach: the rise made
    static double raise_all(Composition& c, const std::vector<std::size_t>& raised, double rise)
    {
        double lowest = -std::numeric_limits<double>::infinity(), highest = std::numeric_limits<double>::infinity();
        for (const std::size_t i : raised)
        {
            const HeightRange range = heights(c, i);
            const double now = c.instruments[i].pose.position.z;
            lowest = std::max(lowest, range.lowest - now);
            highest = std::min(highest, range.highest - now);
        }
        if (raised.empty() || lowest > highest)
            return 0.0;
        const double made = std::clamp(rise, lowest, highest);
        for (const std::size_t i : raised)
        {
            const PlacedInstrument& placed = c.instruments[i];
            Pose pose = placed.pose;
            pose.position.z += made;
            if (!StandInstaller::reachable(c.players.at(placed.player), InstrumentBodies::kind(placed.body), pose))
                return 0.0;
        }
        for (const std::size_t i : raised)
            c.instruments[i].pose.position.z += made;
        return made;
    }

    // instrument `instrument` installed as its player's `slot`-th at its kind's place of their body
    static void install(Composition& c, std::size_t instrument, std::size_t slot)
    {
        PlacedInstrument& placed = c.instruments[instrument];
        const Installed installed = StandInstaller::install(c.players.at(placed.player), placed.body, slot);
        placed.pose = installed.pose;
        InstrumentBodies::set_on_body(placed.body, installed.on_body);
        InstrumentBodies::set_supported(placed.body, installed.supported);
    }

    // "Hand pan N", N the first no instrument is named with
    static std::string free_name(const Composition& c, const InstrumentKind& kind)
    {
        for (std::size_t n = 0;; ++n)
        {
            const std::string name = StandNames::instrument(kind, n);
            if (std::ranges::none_of(c.instruments, [&](const PlacedInstrument& p) { return p.name == name; }))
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
