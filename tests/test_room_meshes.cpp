// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// A place as its faces (scene/geometry/room_meshes.hpp): a shoebox's six faces close it, turned inside, each of its
// own material, their areas and the volume they close those of the box; a face's normal whatever its corners; a face
// missing, or turned outside, leaves the place open.
#include <algorithm>
#include <cmath>
#include <cstddef>

#include "models/room_face.hpp"
#include "models/shoebox_room.hpp"
#include "scene/geometry/room_meshes.hpp"
#include "scene/room/room_finishes.hpp"
#include "support/test_report.hpp"

using namespace grms;

namespace
{
constexpr double CLOSE = 1e-12;

bool near(const Vector3& a, const Vector3& b)
{
    return std::fabs(a.x - b.x) < CLOSE && std::fabs(a.y - b.y) < CLOSE && std::fabs(a.z - b.z) < CLOSE;
}
} // namespace

int main()
{
    test::TestReport report("room_meshes");
    ShoeboxRoom room = RoomFinishes::finished({8.0, 6.0, 2.8}, RoomFinish::studio);
    room.faces[static_cast<std::size_t>(RoomFace::left)] = SurfaceMaterialId::glass_window;
    const RoomMesh mesh = RoomMeshes::of(room);

    report.expect(mesh.faces.size() == 6 && RoomMeshes::closed(mesh), "a shoebox: six faces that close it");
    const Vector3 inward[] = {{1, 0, 0}, {-1, 0, 0}, {0, 1, 0}, {0, -1, 0}, {0, 0, 1}, {0, 0, -1}};
    const double areas[] = {6.0 * 2.8, 6.0 * 2.8, 8.0 * 2.8, 8.0 * 2.8, 8.0 * 6.0, 8.0 * 6.0};
    bool turned = true, sized = true, built = true;
    for (std::size_t f = 0; f < 6; ++f)
    {
        turned = turned && near(RoomMeshes::normal(mesh.faces[f]), inward[f]);
        sized = sized && std::fabs(RoomMeshes::area(mesh.faces[f]) - areas[f]) < CLOSE;
        built = built && mesh.faces[f].material == room.faces[f];
    }
    report.expect(turned, "each face turned inside, in RoomFace's order");
    report.expect(sized, "each face as large as the box's");
    const RoomPolygon& left = mesh.faces[static_cast<std::size_t>(RoomFace::left)];
    report.expect(built && left.material == SurfaceMaterialId::glass_window,
                  "each face of its own material");
    report.expect(std::fabs(RoomMeshes::volume(mesh) - 8.0 * 6.0 * 2.8) < 1e-9, "the volume the faces close");

    // a sloping face, a triangle: its normal and area, whatever corner it starts from
    const RoomPolygon slope{{{0, 0, 0}, {2, 0, 2}, {0, 2, 0}}};
    RoomPolygon turned_slope = slope;
    std::rotate(turned_slope.corners.begin(), turned_slope.corners.begin() + 1, turned_slope.corners.end());
    const double s = 1.0 / std::sqrt(2.0);
    report.expect(near(RoomMeshes::normal(slope), {-s, 0, s}) && near(RoomMeshes::normal(turned_slope), {-s, 0, s}) &&
                      std::fabs(RoomMeshes::area(slope) - 2.0 * std::sqrt(2.0)) < CLOSE,
                  "a sloping face: its normal and area");

    RoomMesh open = mesh;
    open.faces.pop_back();
    RoomMesh outside = mesh;
    std::reverse(outside.faces[0].corners.begin(), outside.faces[0].corners.end());
    report.expect(!RoomMeshes::closed(open) && !RoomMeshes::closed(outside),
                  "a face missing, or one turned outside: the place not closed");
    return report.finish();
}
