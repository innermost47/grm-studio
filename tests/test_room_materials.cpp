// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// The room surfaces absorb what [V08] publishes, at the band centres; between them, a smooth curve that stays within
// its neighbours;
// beyond the measured bands, the nearest measured value; furnishing absorbs in place of the floor over its share. The
// perceptual mixing time is [LKW12] eq. (14).
#include <algorithm>
#include <cmath>
#include <cstddef>
#include <string>

#include "constants/room_materials.hpp"
#include "constants/rooms.hpp"
#include "models/room_face.hpp"
#include "models/shoebox_room.hpp"
#include "scene/room/mixing_time.hpp"
#include "scene/room/room_absorption.hpp"
#include "support/test_report.hpp"

using namespace grms;

namespace
{
constexpr double SLOPE_STEP = 1e-4;        // octaves either side of a centre
constexpr double SLOPE_TOLERANCE = 1e-6;   // the difference of two slopes over that step: second order, ~1e-8
} // namespace

int main()
{
    test::TestReport report("room_materials");

    bool bounded = true, ordered = true;
    for (const SurfaceMaterial& material : rooms::MATERIALS)
    {
        bounded = bounded && material.measured_bands >= 6 && material.measured_bands <= rooms::TABLE_BANDS;
        for (std::size_t b = 0; b < material.measured_bands; ++b)
            bounded = bounded && material.absorption[b] > 0.0 && material.absorption[b] <= 1.0;
    }
    for (std::size_t b = 1; b < rooms::TABLE_BANDS; ++b)
        ordered = ordered && std::fabs(rooms::TABLE_BAND_CENTRES[b] / rooms::TABLE_BAND_CENTRES[b - 1] - 2.0) < 1e-12;
    report.expect(bounded, "every measured coefficient lies in (0, 1], six or seven bands measured");
    report.expect(ordered, "the table's bands are octaves from 125 Hz");

    // the book's values at the band centres: carpet ([V08] 9 mm tufted pile carpet on felt underlay)
    const SurfaceMaterial& carpet = RoomAbsorption::material(SurfaceMaterialId::carpet_tufted);
    report.expect(RoomAbsorption::of(carpet, 125.0) == 0.08 && RoomAbsorption::of(carpet, 1000.0) == 0.60 &&
                      RoomAbsorption::of(carpet, 8000.0) == 0.80,
                  "carpet: 0.08 at 125 Hz, 0.60 at 1 kHz, 0.80 at 8 kHz, as published");
    // between the centres: within its two neighbours, no corner at a centre (the slopes either side agree)
    bool between = true, smooth = true;
    for (const SurfaceMaterial& material : rooms::MATERIALS)
        for (std::size_t b = 0; b + 1 < material.measured_bands; ++b)
        {
            const double low = std::min(material.absorption[b], material.absorption[b + 1]);
            const double high = std::max(material.absorption[b], material.absorption[b + 1]);
            for (int step = 1; step < 10; ++step)
            {
                const double a = RoomAbsorption::of(material, rooms::TABLE_BAND_CENTRES[b] * std::exp2(step / 10.0));
                between = between && a >= low - 1e-12 && a <= high + 1e-12;
            }
            const double centre = rooms::TABLE_BAND_CENTRES[b + 1];
            const double here = RoomAbsorption::of(material, centre);
            const double below = here - RoomAbsorption::of(material, centre * std::exp2(-SLOPE_STEP));
            const double above = RoomAbsorption::of(material, centre * std::exp2(SLOPE_STEP)) - here;
            smooth = smooth && std::fabs(above - below) <= SLOPE_TOLERANCE;
        }
    report.expect(between, "between two centres, every coefficient stays within its two published neighbours");
    report.expect(smooth, "no corner at a centre: the slopes either side of it agree");
    report.expect(RoomAbsorption::of(carpet, 31.5) == 0.08 && RoomAbsorption::of(carpet, 16000.0) == 0.80,
                  "below 125 Hz and above 8 kHz, the nearest measured value is held");

    // a material measured to 4 kHz only holds its 4 kHz value above (fissured ceiling tile: 0.99)
    const SurfaceMaterial& tile = RoomAbsorption::material(SurfaceMaterialId::ceiling_fissured_tile);
    report.expect(RoomAbsorption::of(tile, 6000.0) == 0.99 && RoomAbsorption::of(tile, 8000.0) == 0.99,
                  "a material measured to 4 kHz holds 0.99 above it, never the table's empty 8 kHz slot");

    // 30 % of a wooden floor (16 mm on studs, 0.09 at 1 kHz) in upholstered seats (0.89): 0.09 + 0.3 (0.89 - 0.09)
    ShoeboxRoom room;
    room.size = {7.0, 5.0, 3.0};
    room.faces.fill(SurfaceMaterialId::hard_surface);
    room.faces[static_cast<std::size_t>(RoomFace::floor)] = SurfaceMaterialId::wood_16mm;
    room.furnished_share = 0.3;
    report.expect_near(RoomAbsorption::of_face(room, RoomFace::floor, 1000.0), 0.09 + 0.3 * (0.89 - 0.09), 1e-12,
                       "a floor furnished at 30 % absorbs 30 % of its area as the seats");
    report.expect(RoomAbsorption::of_face(room, RoomFace::ceiling, 1000.0) == 0.03,
                  "the furnishing leaves the other faces alone");

    // [LKW12] eq. (14): t_mp95 = 0.0117 V + 50.1 ms
    ShoeboxRoom hall;
    hall.size = {20.0, 10.0, 5.0};
    report.expect_near(MixingTime::perceptual(hall), (0.0117 * 1000.0 + 50.1) * 1e-3, 1e-12,
                       "a 1000 m3 room mixes after 0.0117 V + 50.1 ms");
    return report.finish();
}
