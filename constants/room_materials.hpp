// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// What room surfaces absorb: random-incidence absorption coefficients at 125, 250, 500, 1000, 2000, 4000 and 8000 Hz
// from the annex of [V08] (constants/rooms.hpp), as transcribed by pyroomacoustics (LCAV/pyroomacoustics,
// pyroomacoustics/data/materials.json, the source its parameters.py names; keys given below, read on 09/12/2026). The
// same table as GRM Monolith's. The book gives single values, no spread: they are not measurements of a GRM network,
// they set what each wall reflects. Materials published without the 8 kHz band have six measured bands.
#pragma once

#include <array>
#include <cstddef>

#include "models/surface_material.hpp"
#include "models/surface_material_id.hpp"

namespace grms::rooms
{
inline constexpr std::size_t MATERIAL_COUNT = static_cast<std::size_t>(SurfaceMaterialId::count);

// in the order of SurfaceMaterialId
inline constexpr std::array<SurfaceMaterial, MATERIAL_COUNT> MATERIALS{{
    // rough_concrete
    {"Concrete", "Rough concrete", {0.02, 0.03, 0.03, 0.03, 0.04, 0.07, 0.07}},
    // concrete_floor
    {"Concrete floor", "Concrete floor", {0.01, 0.03, 0.05, 0.02, 0.02, 0.02, 0.02}},
    // brickwork
    {"Brick", "Walls, rendered brickwork", {0.01, 0.02, 0.02, 0.03, 0.03, 0.04, 0.04}},
    // limestone_wall
    {"Limestone", "Limestone walls", {0.02, 0.02, 0.03, 0.04, 0.05, 0.05, 0.05}},
    // ceramic_tiles
    {"Tiles", "Ceramic tiles with a smooth surface", {0.01, 0.01, 0.01, 0.02, 0.02, 0.02, 0.02}},
    // marble_floor
    {"Marble", "Marble floor", {0.01, 0.01, 0.01, 0.02, 0.02, 0.02, 0.02}},
    // hard_surface
    {"Plaster", "Walls, hard surfaces average (brick walls, plaster, hard floors, etc.)",
     {0.02, 0.02, 0.03, 0.03, 0.04, 0.05, 0.05}},
    // plasterboard
    {"Plasterboard", "2 * 13 mm plasterboard on steel frame, 50 mm mineral wool in cavity, surface painted",
     {0.15, 0.10, 0.06, 0.04, 0.04, 0.05, 0.05}},
    // ceiling_plasterboard
    {"Plasterboard ceiling", "Plasterboard ceiling on battens with large air-space above",
     {0.20, 0.15, 0.10, 0.08, 0.04, 0.02, 0.0}, 6},
    // wooden_lining
    {"Wood lining", "Wooden lining, 12 mm fixed on frame", {0.27, 0.23, 0.22, 0.15, 0.10, 0.07, 0.06}},
    // wood_16mm
    {"Wood", "16 mm wood on 40 mm studs", {0.18, 0.12, 0.10, 0.09, 0.08, 0.07, 0.07}},
    // linoleum_on_concrete
    {"Linoleum", "Linoleum, asphalt, rubber, or cork tile on concrete", {0.02, 0.03, 0.03, 0.03, 0.03, 0.02, 0.0}, 6},
    // glass_window
    {"Glass", "Glass window, 0.68 kg/m2", {0.10, 0.05, 0.04, 0.03, 0.03, 0.03, 0.03}},
    // carpet_tufted_9m
    {"Carpet", "9 mm tufted pile carpet on felt underlay", {0.08, 0.08, 0.30, 0.60, 0.75, 0.80, 0.80}},
    // curtains_cotton_0.5
    {"Curtains", "Cotton curtains (0.5 kg/m2) draped to 3/4 area approx. 130 mm from wall",
     {0.30, 0.45, 0.65, 0.56, 0.59, 0.71, 0.71}},
    // rockwool_50mm_80kgm3
    {"Absorber panels", "Rockwool thickness = 50 mm, 80 kg/m3", {0.22, 0.60, 0.92, 0.90, 0.88, 0.88, 0.88}},
    // ceiling_fissured_tile
    {"Acoustic tiles", "Fissured ceiling tile", {0.49, 0.53, 0.53, 0.75, 0.92, 0.99, 0.0}, 6},
    // ceiling_fibre_absorber
    {"Absorber", "Fibre absorber on perforated sheet metal cartridge, 200 mm cavity filled with 20 mm mineral wool",
     {0.48, 0.97, 1.00, 0.97, 1.00, 1.00, 1.00}},
    // chairs_upholstered_cloth
    {"Upholstered seats", "Empty chairs, upholstered with cloth cover (2 seats per m2)",
     {0.44, 0.60, 0.77, 0.89, 0.82, 0.70, 0.70}},
}};

// what furnishes a room: it covers a share of the floor and absorbs there in place of the floor's material
inline constexpr SurfaceMaterialId FURNISHING = SurfaceMaterialId::upholstered_seats;
} // namespace grms::rooms
