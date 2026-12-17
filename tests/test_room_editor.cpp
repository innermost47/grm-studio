// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// The room built while composing (session/room/room_editor.hpp): its size held between the smallest room and the
// largest, the players kept inside with their stands, a face's material, a finish that keeps the size; a face moved by
// its handle: the far walls and the ceiling grow the room as they are, the walls at the axes' origin move what is
// inside along with the axes (so it stays where it stands), the floor stays.
#include <algorithm>
#include <cmath>
#include <cstddef>
#include <vector>

#include "constants/body.hpp"
#include "constants/handpan/scales.hpp"
#include "constants/places.hpp"
#include "constants/room_tail.hpp"
#include "constants/rooms.hpp"
#include "kit/vector_math.hpp"
#include "models/composition.hpp"
#include "scene/room/room_finishes.hpp"
#include "session/players/stand_editor.hpp"
#include "session/room/room_editor.hpp"
#include "support/hand_pan_bodies.hpp"
#include "support/test_report.hpp"

using namespace grms;

namespace
{
constexpr double CLOSE = 1e-9;

// an 8 x 6 x 2.8 m studio, a player near its far corner, a hand pan on their lap
Composition corner_player()
{
    Composition c;
    c.room = RoomFinishes::finished({8.0, 6.0, 2.8}, RoomFinish::studio);
    Player player;
    player.place = {{7.0, 5.0, 0.0}, 30.0};
    c.players = {player};
    const std::vector<int> kurd(handpan::D_KURD.begin(), handpan::D_KURD.end());
    StandEditor::add(c, 0, test::hand_pan(kurd));
    return c;
}
} // namespace

int main()
{
    test::TestReport report("room_editor");
    const double margin = 0.5 * body::PLAYERS_APART;

    const Vector3 held{rooms::SMALLEST_ROOM.x, room_tail::LARGEST_ROOM.y, 2.5};
    report.expect(RoomEditor::held({1.0, 100.0, 2.5}) == held,
                  "a size held between the smallest room and the largest");

    const Pose inside = RoomEditor::inside({{-1.0, 9.0, 4.0}, 45.0}, {8.0, 6.0, 2.8});
    report.expect(std::fabs(inside.position.x - margin) < CLOSE &&
                      std::fabs(inside.position.y - (6.0 - margin)) < CLOSE &&
                      inside.position.z == 2.8 && inside.yaw == 45.0,
                  "a place kept inside, away from the walls, its heading kept");

    Composition grown = corner_player();
    const Composition before = grown;
    RoomEditor::resize(grown, {12.0, 9.0, 4.0});
    report.expect(grown.room.size == Vector3{12.0, 9.0, 4.0} && grown.players == before.players &&
                      grown.instruments == before.instruments && grown.room.faces == before.room.faces,
                  "a room grown: no one moves, the faces kept");

    Composition shrunk = corner_player();
    RoomEditor::resize(shrunk, {4.0, 4.0, 2.5});
    const Pose& moved = shrunk.players[0].place;
    const Vector3 travel{moved.position.x - before.players[0].place.position.x,
                         moved.position.y - before.players[0].place.position.y, 0.0};
    const Pose& pan = shrunk.instruments[0].pose;
    const Pose& pan_before = before.instruments[0].pose;
    report.expect(std::fabs(moved.position.x - (4.0 - margin)) < CLOSE &&
                      std::fabs(moved.position.y - (4.0 - margin)) < CLOSE && moved.yaw == 30.0 &&
                      std::fabs(pan.position.x - pan_before.position.x - travel.x) < CLOSE &&
                      std::fabs(pan.position.y - pan_before.position.y - travel.y) < CLOSE,
                  "a room shrunk: the player kept inside, their hand pan moved with them");

    Composition faced = corner_player();
    RoomEditor::set_face(faced, RoomFace::ceiling, SurfaceMaterialId::wooden_lining);
    report.expect(faced.room.faces[static_cast<std::size_t>(RoomFace::ceiling)] == SurfaceMaterialId::wooden_lining &&
                      faced.room.faces[static_cast<std::size_t>(RoomFace::floor)] ==
                          before.room.faces[static_cast<std::size_t>(RoomFace::floor)],
                  "a face's material, the others kept");

    Composition finished = corner_player();
    finished.room.furnished_share = 0.3;
    RoomEditor::finish(finished, RoomFinish::dead);
    report.expect(finished.room.faces == RoomFinishes::finished({8.0, 6.0, 2.8}, RoomFinish::dead).faces &&
                      finished.room.size == before.room.size && finished.room.furnished_share == 0.3,
                  "a finish: every face, the size and the furniture kept");

    Composition booth = corner_player();
    RoomEditor::start_from(booth, places::PRESETS[2]);
    const Pose& in_booth = booth.players[0].place;
    report.expect(booth.room_name == "Vocal booth" && booth.room.size == places::PRESETS[2].size &&
                      booth.room.faces == RoomFinishes::finished(places::PRESETS[2].size, RoomFinish::dead).faces &&
                      in_booth.position.x <= places::PRESETS[2].size.x - margin &&
                      in_booth.position.y <= places::PRESETS[2].size.y - margin && RoomEditor::preset_of(booth) == 2U,
                  "a place offered: its name, size and finish, the player inside, the place told back");
    RoomEditor::set_face(booth, RoomFace::floor, SurfaceMaterialId::marble_floor);
    report.expect(!RoomEditor::preset_of(booth), "a face changed: no longer the place offered");
    bool offered = true;
    for (const PlacePreset& place : places::PRESETS)
        offered = offered && RoomEditor::held(place.size) == place.size;
    report.expect(offered, "every place offered within the sizes a shoebox can take");

    // a face moved by its handle
    Composition front = corner_player();
    RoomEditor::move_face(front, RoomFace::front, 2.0);
    report.expect(front.room.size == Vector3{10.0, 6.0, 2.8} && front.origin == Vector3{} &&
                      front.players == before.players &&
                      front.instruments == before.instruments,
                  "the front wall moved out: the room 2 m longer, no one moved");
    Composition back = corner_player();
    RoomEditor::move_face(back, RoomFace::back, 2.0);
    const Pose& carried = back.players[0].place;
    const Pose& carried_pan = back.instruments[0].pose;
    report.expect(back.room.size == Vector3{10.0, 6.0, 2.8} && back.origin == Vector3{-2.0, 0.0, 0.0} &&
                      std::fabs(carried.position.x - 9.0) < CLOSE && carried.position.y == 5.0 &&
                      std::fabs(carried_pan.position.x - pan_before.position.x - 2.0) < CLOSE,
                  "the back wall moved out: the room 2 m longer, its axes' origin 2 m back, the player and their hand "
                  "pan 2 m on along x (where they stood in the place)");
    Composition right = corner_player();
    RoomEditor::move_face(right, RoomFace::right, -10.0);
    const Vector3 in = VectorMath::scale(right.origin, -1.0);
    report.expect(right.room.size.y == rooms::SMALLEST_ROOM.y &&
                      in == Vector3{0.0, rooms::SMALLEST_ROOM.y - 6.0, 0.0} &&
                      std::fabs(right.players[0].place.position.y -
                                std::min(5.0 + in.y, rooms::SMALLEST_ROOM.y - margin)) < CLOSE,
                  "the right wall moved in past the smallest room: held there, the player moved by what it moved "
                  "and kept inside");
    Composition up = corner_player();
    RoomEditor::move_face(up, RoomFace::floor, 1.0);
    const bool floor_kept = up == corner_player();
    RoomEditor::move_face(up, RoomFace::ceiling, 1.0);
    report.expect(floor_kept && up.origin == Vector3{} && up.room.size == Vector3{8.0, 6.0, 3.8} && up.players == before.players,
                  "the floor stays; the ceiling raised: the room 1 m higher, no one moved");
    return report.finish();
}
