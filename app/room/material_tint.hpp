// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// The colour a material is drawn in (ticket 36): what it absorbs said at a glance, along the temper series of the
// palette (constants/ui/colours.hpp), from the straw of a face that sends the sound back to the blue of one that keeps
// it. What it absorbs is its mean over the mid octave bands a room's reverberation is told by [ISO3382], from the
// measured table (constants/room_materials.hpp [V08]). No JUCE.
#pragma once

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>

#include "constants/rooms.hpp"
#include "constants/ui/colours.hpp"
#include "models/surface_material_id.hpp"
#include "scene/room/room_absorption.hpp"

namespace grms::ui
{
class MaterialTint
{
public:
    // its absorption coefficient over the mid bands, 0 to 1
    static double absorbs(SurfaceMaterialId material)
    {
        double sum = 0.0;
        for (const double band : rooms::MID_BANDS)
            sum += RoomAbsorption::of(RoomAbsorption::material(material), band);
        return std::clamp(sum / static_cast<double>(rooms::MID_BANDS.size()), 0.0, 1.0);
    }

    // the colour of `share` along the series (0 the first colour, 1 the last), blended between its two neighbours
    static std::uint32_t along(double share)
    {
        const auto last = static_cast<double>(colours::TEMPER.size() - 1);
        const double place = std::clamp(share, 0.0, 1.0) * last;
        const auto below = static_cast<std::size_t>(std::floor(place));
        const std::size_t above = std::min(below + 1, colours::TEMPER.size() - 1);
        const double t = place - static_cast<double>(below);
        std::uint32_t blended = 0;
        for (const int shift : {24, 16, 8, 0})
        {
            const double a = static_cast<double>((colours::TEMPER[below] >> shift) & 0xffU);
            const double b = static_cast<double>((colours::TEMPER[above] >> shift) & 0xffU);
            blended |= static_cast<std::uint32_t>(std::lround(a + t * (b - a))) << shift;
        }
        return blended;
    }

    static std::uint32_t of(SurfaceMaterialId material) { return along(absorbs(material)); }
};
} // namespace grms::ui
