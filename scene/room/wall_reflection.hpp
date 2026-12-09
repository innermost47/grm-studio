// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// What the walls an image source stands behind leave of its pressure: each reflection keeps 1 - alpha of the
// intensity (alpha the face's random-incidence absorption coefficient, scene/room/room_absorption.hpp), so the
// pressure keeps sqrt(1 - alpha) per reflection.
#pragma once

#include <cmath>
#include <cstddef>

#include "constants/rooms.hpp"
#include "models/image_source.hpp"
#include "models/room_face.hpp"
#include "models/shoebox_room.hpp"
#include "scene/listener/path_filter.hpp"
#include "scene/room/room_absorption.hpp"

namespace grms
{
class WallReflection final : public PathFilter
{
public:
    // holds both: they must outlive the reflection
    WallReflection(const ShoeboxRoom& room, const ImageSource& image) : room_(room), image_(image) {}

    double gain(double frequency) const override
    {
        double intensity = 1.0;
        for (std::size_t face = 0; face < rooms::FACES; ++face)
        {
            const int hits = image_.hits[face];
            if (hits > 0)
                intensity *= std::pow(1.0 - RoomAbsorption::of_face(room_, static_cast<RoomFace>(face), frequency),
                                      hits);
        }
        return std::sqrt(intensity);
    }

private:
    const ShoeboxRoom& room_;
    const ImageSource& image_;
};
} // namespace grms
