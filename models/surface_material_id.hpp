// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// A material of constants/room_materials.hpp, by its place in the table. Sessions will store it: append only, never
// reorder.
#pragma once

#include <cstddef>

namespace grms
{
enum class SurfaceMaterialId : std::size_t
{
    rough_concrete,
    concrete_floor,
    brickwork,
    limestone_wall,
    ceramic_tiles,
    marble_floor,
    hard_surface,
    plasterboard,
    ceiling_plasterboard,
    wooden_lining,
    wood_16mm,
    linoleum_on_concrete,
    glass_window,
    carpet_tufted,
    curtains_cotton,
    rockwool_panels,
    ceiling_fissured_tile,
    ceiling_fibre_absorber,
    upholstered_seats,
    count,
};
} // namespace grms
