// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// A place as its faces (models/room_mesh.hpp): a shoebox's six (in models/room_face.hpp's order, each of its own
// material), a face's normal into the place (Newell's method, exact for any flat polygon) and its area, the volume the
// faces close (the divergence theorem), and whether they close it (each edge shared by two faces, once each way).
#pragma once

#include <array>
#include <cstddef>
#include <utility>
#include <vector>

#include "kit/vector_math.hpp"
#include "models/room_face.hpp"
#include "models/room_mesh.hpp"
#include "models/room_polygon.hpp"
#include "models/shoebox_room.hpp"
#include "models/vector3.hpp"

namespace grms
{
class RoomMeshes
{
public:
    // the six faces of `room`, in RoomFace's order
    static RoomMesh of(const ShoeboxRoom& room)
    {
        const double x = room.size.x, y = room.size.y, z = room.size.z;
        const std::array<std::vector<Vector3>, 6> corners{{
            {{0, 0, 0}, {0, y, 0}, {0, y, z}, {0, 0, z}}, // back, x = 0
            {{x, 0, 0}, {x, 0, z}, {x, y, z}, {x, y, 0}}, // front, x = size
            {{0, 0, 0}, {0, 0, z}, {x, 0, z}, {x, 0, 0}}, // right, y = 0
            {{0, y, 0}, {x, y, 0}, {x, y, z}, {0, y, z}}, // left, y = size
            {{0, 0, 0}, {x, 0, 0}, {x, y, 0}, {0, y, 0}}, // floor
            {{0, 0, z}, {0, y, z}, {x, y, z}, {x, 0, z}}, // ceiling
        }};
        RoomMesh mesh;
        for (std::size_t f = 0; f < corners.size(); ++f)
            mesh.faces.push_back({corners[f], room.faces[f]});
        return mesh;
    }

    // twice the face's area along its normal into the place (Newell)
    static Vector3 newell(const RoomPolygon& face)
    {
        Vector3 n{};
        const std::size_t count = face.corners.size();
        for (std::size_t i = 0; i < count; ++i)
        {
            const Vector3& a = face.corners[i];
            const Vector3& b = face.corners[(i + 1) % count];
            n.x += (a.y - b.y) * (a.z + b.z);
            n.y += (a.z - b.z) * (a.x + b.x);
            n.z += (a.x - b.x) * (a.y + b.y);
        }
        return n;
    }

    static double area(const RoomPolygon& face) { return 0.5 * VectorMath::length(newell(face)); } // m2

    // the mean of the face's corners (its middle, for a convex face)
    static Vector3 centre(const RoomPolygon& face)
    {
        Vector3 sum{};
        for (const Vector3& corner : face.corners)
            sum = VectorMath::add(sum, corner);
        return face.corners.empty() ? sum : VectorMath::scale(sum, 1.0 / static_cast<double>(face.corners.size()));
    }

    // the face's unit normal, into the place
    static Vector3 normal(const RoomPolygon& face) { return VectorMath::unit(newell(face)); }

    // the volume the faces close (m3): with normals inward, -1/3 of the sum of each face's point along its normal
    // times its area
    static double volume(const RoomMesh& mesh)
    {
        double sum = 0.0;
        for (const RoomPolygon& face : mesh.faces)
            sum += VectorMath::dot(face.corners.front(), newell(face));
        return -sum / 6.0;
    }

    // every edge shared by exactly one other face, run the other way: the faces close the place, all turned inside
    static bool closed(const RoomMesh& mesh)
    {
        std::vector<std::pair<Vector3, Vector3>> edges;
        for (const RoomPolygon& face : mesh.faces)
            for (std::size_t i = 0; i < face.corners.size(); ++i)
                edges.emplace_back(face.corners[i], face.corners[(i + 1) % face.corners.size()]);
        for (const auto& [a, b] : edges)
        {
            std::size_t same = 0, back = 0;
            for (const auto& [c, d] : edges)
            {
                same += c == a && d == b ? 1U : 0U;
                back += c == b && d == a ? 1U : 0U;
            }
            if (same != 1 || back != 1)
                return false;
        }
        return true;
    }
};
} // namespace grms
