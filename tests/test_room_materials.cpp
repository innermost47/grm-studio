// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// The room surfaces absorb what [V08] publishes, at the band centres; between them, the log-frequency interpolation;
// beyond the measured bands, the nearest measured value; furnishing absorbs in place of the floor over its share. The
// perceptual mixing time is [LKW12] eq. (14).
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
    report.expect_near(RoomAbsorption::of(carpet, std::sqrt(1000.0 * 2000.0)), 0.5 * (0.60 + 0.75), 1e-12,
                       "carpet halfway (in log frequency) between 1 and 2 kHz: the mean of the two");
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
