// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// What building the room does to what is composed (ticket 36): its size, held between the smallest room a shoebox can
// be made and the largest the studio holds (constants/rooms.hpp, constants/room_tail.hpp), each player kept inside
// with their stand, half body::PLAYERS_APART from the walls (as session/players/stand_editor.hpp places them); a
// face's material; a finish for every face (scene/room/room_finishes.hpp); a place offered to start from
// (constants/places.hpp); a wall or the ceiling moved out or in, what is inside left where it stands.
#pragma once

#include <algorithm>
#include <cstddef>
#include <optional>
#include <string>

#include "constants/body.hpp"
#include "constants/places.hpp"
#include "constants/room_tail.hpp"
#include "constants/rooms.hpp"
#include "kit/vector_math.hpp"
#include "models/composition.hpp"
#include "models/place_preset.hpp"
#include "models/pose.hpp"
#include "models/room_face.hpp"
#include "models/room_finish.hpp"
#include "models/surface_material_id.hpp"
#include "models/vector3.hpp"
#include "scene/room/room_finishes.hpp"
#include "session/players/stand_editor.hpp"

namespace grms
{
class RoomEditor
{
public:
    // `size` held between the smallest room and the largest
    static Vector3 held(const Vector3& size)
    {
        const Vector3& least = rooms::SMALLEST_ROOM;
        const Vector3& most = room_tail::LARGEST_ROOM;
        return {std::clamp(size.x, least.x, most.x), std::clamp(size.y, least.y, most.y),
                std::clamp(size.z, least.z, most.z)};
    }

    // `pose` kept in a room of `size`: half body::PLAYERS_APART from each wall, between the floor and the ceiling
    static Pose inside(Pose pose, const Vector3& size)
    {
        const double margin = 0.5 * body::PLAYERS_APART;
        pose.position = {std::clamp(pose.position.x, margin, size.x - margin),
                         std::clamp(pose.position.y, margin, size.y - margin),
                         std::clamp(pose.position.z, 0.0, size.z)};
        return pose;
    }

    // the room made `size` (held), each player moved inside with their stand
    static void resize(Composition& c, const Vector3& size)
    {
        c.room.size = held(size);
        for (std::size_t p = 0; p < c.players.size(); ++p)
        {
            const Pose kept = inside(c.players[p].place, c.room.size);
            if (!(kept == c.players[p].place))
                StandEditor::move_player(c, p, kept);
        }
    }

    // the axis a face stands across (back and front: x, right and left: y, floor and ceiling: z), and whether it is the
    // one at 0 on it (where the room's axes start)
    static std::size_t axis_of(RoomFace face) { return static_cast<std::size_t>(face) / 2; }
    static bool at_origin(RoomFace face) { return static_cast<std::size_t>(face) % 2 == 0; }

    // `face` moved out by `by` m (in: negative), the room held between the smallest and the largest; what is inside
    // stays where it stands in the place, so a face at the axes' origin moves everything else along its axis by what
    // it grew (each player with their stand, then kept inside). The floor stays: what stands on it would float. Returns
    // how far the axes' origin moved under what is inside (what the listener, not composed, is moved by)
    static Vector3 move_face(Composition& c, RoomFace face, double by)
    {
        if (face == RoomFace::floor)
            return {};
        const std::size_t axis = axis_of(face);
        Vector3 size = c.room.size;
        VectorMath::component(size, axis) += by;
        size = held(size);
        Vector3 shift{};
        if (at_origin(face))
        {
            VectorMath::component(shift, axis) =
                VectorMath::component(size, axis) - VectorMath::component(c.room.size, axis);
            for (std::size_t p = 0; p < c.players.size(); ++p)
            {
                Pose moved = c.players[p].place;
                moved.position = VectorMath::add(moved.position, shift);
                StandEditor::move_player(c, p, moved);
            }
        }
        resize(c, size);
        return shift;
    }

    static void set_face(Composition& c, RoomFace face, SurfaceMaterialId material)
    {
        c.room.faces[static_cast<std::size_t>(face)] = material;
    }

    // every face of the room finished as `finish` says, its size and furniture kept
    static void finish(Composition& c, RoomFinish finish)
    {
        c.room.faces = RoomFinishes::finished(c.room.size, finish).faces;
    }

    // the room made as `place` is: its name, size (the players kept inside) and finish
    static void start_from(Composition& c, const PlacePreset& place)
    {
        c.room_name = std::string(place.name);
        resize(c, place.size);
        finish(c, place.finish);
    }

    // the place offered `c`'s room is, if it is one of them as offered (its name, size and finish)
    static std::optional<std::size_t> preset_of(const Composition& c)
    {
        for (std::size_t p = 0; p < places::PRESETS.size(); ++p)
        {
            const PlacePreset& place = places::PRESETS[p];
            if (c.room_name == place.name && c.room.size == place.size &&
                c.room.faces == RoomFinishes::finished(place.size, place.finish).faces)
                return p;
        }
        return std::nullopt;
    }
};
} // namespace grms
