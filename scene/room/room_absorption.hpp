// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// What a room's surfaces absorb at any frequency. A material's coefficient is interpolated in log frequency between
// the published band centres and held beyond its measured bands (constants/rooms.hpp). The furnishing covers its share
// of the floor and absorbs there in place of the floor's material, area for area: the floor absorbs the mean of the
// two, weighted by the areas they cover (the equivalent absorption area, as Sabine's formula takes it; Kuttruff, Room
// Acoustics).
#pragma once

#include <algorithm>
#include <cmath>
#include <cstddef>

#include "constants/room_materials.hpp"
#include "constants/rooms.hpp"
#include "models/room_face.hpp"
#include "models/shoebox_room.hpp"
#include "models/surface_material.hpp"
#include "models/surface_material_id.hpp"

namespace grms
{
class RoomAbsorption
{
public:
    static const SurfaceMaterial& material(SurfaceMaterialId id)
    {
        return rooms::MATERIALS[static_cast<std::size_t>(id)];
    }

    static double of(const SurfaceMaterial& material, double frequency)
    {
        const auto& centres = rooms::TABLE_BAND_CENTRES;
        const std::size_t last = material.measured_bands - 1;
        if (frequency <= centres[0])
            return material.absorption[0];
        if (frequency >= centres[last])
            return material.absorption[last];
        std::size_t band = 1;
        while (frequency > centres[band])
            ++band;
        const double t = std::log(frequency / centres[band - 1]) / std::log(centres[band] / centres[band - 1]);
        return material.absorption[band - 1] + t * (material.absorption[band] - material.absorption[band - 1]);
    }

    static double of_face(const ShoeboxRoom& room, RoomFace face, double frequency)
    {
        const double alpha = of(material(room.faces[static_cast<std::size_t>(face)]), frequency);
        if (face != RoomFace::floor)
            return alpha;
        const double share = std::clamp(room.furnished_share, 0.0, 1.0);
        return alpha + share * (of(material(rooms::FURNISHING), frequency) - alpha);
    }
};
} // namespace grms
