// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// The image sources of a shoebox room (J. B. Allen, D. A. Berkley, "Image method for efficiently simulating
// small-room acoustics", J. Acoust. Soc. Am. 65(4), 1979). Along an axis of length L, the source at s has an image in
// every unfolded copy k of the room: at k L + s when k is even, at k L + (L - s) when k is odd (mirrored). Reaching
// it, the sound crosses |k| copies' boundaries: for k > 0 the planes L, 2L... k L, the odd ones being the face at L
// and the even ones the face at 0; for k < 0 the planes 0, -L... (k + 1) L, the face at 0 first. Images are given up
// to a distance from the listener, nearest first; the direct sound is the first.
#pragma once

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <vector>

#include "constants/rooms.hpp"
#include "models/image_source.hpp"
#include "models/shoebox_room.hpp"
#include "models/vector3.hpp"

namespace grms
{
class ImageSources
{
public:
    static std::vector<ImageSource> within(const ShoeboxRoom& room, const Vector3& source, const Vector3& listener,
                                           double max_distance)
    {
        const std::array<double, rooms::AXES> size{room.size.x, room.size.y, room.size.z};
        const std::array<double, rooms::AXES> from{source.x, source.y, source.z};
        const std::array<double, rooms::AXES> to{listener.x, listener.y, listener.z};

        std::array<std::vector<Unfolded>, rooms::AXES> axes;
        for (std::size_t a = 0; a < rooms::AXES; ++a)
            axes[a] = unfold(size[a], from[a], to[a], max_distance);

        std::vector<ImageSource> images;
        for (const Unfolded& x : axes[0])
            for (const Unfolded& y : axes[1])
                for (const Unfolded& z : axes[2])
                {
                    const double dx = x.position - to[0], dy = y.position - to[1], dz = z.position - to[2];
                    if (dx * dx + dy * dy + dz * dz > max_distance * max_distance)
                        continue;
                    ImageSource image;
                    image.position = {x.position, y.position, z.position};
                    const std::array<const Unfolded*, rooms::AXES> along{&x, &y, &z};
                    for (std::size_t a = 0; a < rooms::AXES; ++a)
                    {
                        image.mirrored[a] = along[a]->mirrored;
                        image.hits[2 * a] = along[a]->low_hits;
                        image.hits[2 * a + 1] = along[a]->high_hits;
                        image.copy.index[a] = along[a]->copy;
                    }
                    images.push_back(image);
                }

        std::ranges::sort(images, {}, [&](const ImageSource& image) { return squared_distance(image.position, listener); });
        return images;
    }

    // the most images any source and listener in `room` can have within `max_distance` of the listener: every copy of
    // the room holds one image, and along an axis of length L the image in copy k (|k| >= 1) stands at least
    // (|k| - 1) L from a listener inside the room, wherever both are; the copies whose nearest possible image comes
    // within reach are counted
    static std::size_t bound(const ShoeboxRoom& room, double max_distance)
    {
        const std::array<double, rooms::AXES> size{room.size.x, room.size.y, room.size.z};
        std::array<std::vector<double>, rooms::AXES> nearest; // the squared distances along each axis, copy by copy
        for (std::size_t a = 0; a < rooms::AXES; ++a)
        {
            const auto reach = static_cast<long>(std::floor(max_distance / size[a])) + 1;
            for (long k = -reach; k <= reach; ++k)
            {
                const double d = static_cast<double>(std::max(0L, (k < 0 ? -k : k) - 1)) * size[a];
                nearest[a].push_back(d * d);
            }
        }
        const double reach = max_distance * max_distance;
        std::size_t count = 0;
        for (const double x : nearest[0])
            for (const double y : nearest[1])
                for (const double z : nearest[2])
                    if (x + y + z <= reach)
                        ++count;
        return count;
    }

private:
    // one axis of an image: the copy it stands in, where, and the faces at 0 (low) and at L (high) its sound meets
    struct Unfolded
    {
        int copy;
        double position;
        bool mirrored;
        int low_hits, high_hits;
    };

    static std::vector<Unfolded> unfold(double length, double source, double listener, double max_distance)
    {
        // copy k spans [k L, (k + 1) L]: only copies that come within max_distance of the listener
        const auto first = static_cast<long>(std::floor((listener - max_distance) / length));
        const auto last = static_cast<long>(std::floor((listener + max_distance) / length));
        std::vector<Unfolded> out;
        for (long k = first; k <= last; ++k)
        {
            const bool odd = (k % 2) != 0;
            const double position = static_cast<double>(k) * length + (odd ? length - source : source);
            const int crossed = static_cast<int>(k < 0 ? -k : k);
            const int toward = (crossed + 1) / 2, away = crossed / 2; // the first face crossed is met once more
            out.push_back({static_cast<int>(k), position, odd, k < 0 ? toward : away, k > 0 ? toward : away});
        }
        return out;
    }

    static double squared_distance(const Vector3& a, const Vector3& b)
    {
        const double dx = a.x - b.x, dy = a.y - b.y, dz = a.z - b.z;
        return dx * dx + dy * dy + dz * dz;
    }
};
} // namespace grms
