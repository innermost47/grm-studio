// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// What the walls an image source stands behind leave of its pressure: each reflection keeps 1 - alpha of the
// intensity (scene/room/face_reflectance.hpp), so the pressure keeps sqrt(1 - alpha) per reflection.
#pragma once

#include <cmath>
#include <cstddef>

#include "constants/rooms.hpp"
#include "models/image_source.hpp"
#include "scene/listener/path_filter.hpp"
#include "scene/room/face_reflectance.hpp"

namespace grms
{
class WallReflection final : public PathFilter
{
public:
    // holds both: they must outlive the reflection
    WallReflection(const FaceReflectance& faces, const ImageSource& image) : faces_(faces), image_(image) {}

    double gain(std::size_t bin) const override
    {
        double intensity = 1.0;
        for (std::size_t face = 0; face < rooms::FACES; ++face)
            for (int hit = 0; hit < image_.hits[face]; ++hit)
                intensity *= faces_.kept(face, bin);
        return std::sqrt(intensity);
    }

private:
    const FaceReflectance& faces_;
    const ImageSource& image_;
};
} // namespace grms
