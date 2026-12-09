// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// What a room's surfaces absorb at any frequency. A material's coefficient passes through its published values at the
// band centres, smooth and without overshoot between them in log frequency (kit/monotone_cubic.hpp: a real absorption
// curve has no corner, and a corner is what a room's network cannot follow), held beyond its measured bands
// (constants/rooms.hpp). The furnishing covers its share of the floor and absorbs there in place of the floor's
// material, area for area: the floor absorbs the mean of the two, weighted by the areas they cover (the equivalent
// absorption area, as Sabine's formula takes it; Kuttruff, Room Acoustics).
#pragma once

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <span>

#include "constants/room_materials.hpp"
#include "constants/rooms.hpp"
#include "kit/monotone_cubic.hpp"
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
        // octave bands from TABLE_BAND_CENTRES[0]: the position in the table is log2(f / 125 Hz)
        const double position = std::log2(frequency / rooms::TABLE_BAND_CENTRES[0]);
        return MonotoneCubic::at(std::span<const double>(material.absorption.data(), material.measured_bands),
                                 position);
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
