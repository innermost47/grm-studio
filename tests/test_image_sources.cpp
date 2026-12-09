// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// The image sources of a shoebox room are those of the source mirrored across its faces, one face after another
// (every sequence up to the third reflection, built here independently), each met face counted; the direct sound comes
// first, the others nearest first; far away, their number grows as the sphere's volume over the room's. Each image
// names its copy of the room (Allen & Berkley: k L + s along an axis when k is even, k L + L - s when odd), one image
// per copy. No source and listener have more images within a distance than the room's bound.
#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <map>
#include <numbers>
#include <set>
#include <string>
#include <tuple>
#include <vector>

#include "constants/rooms.hpp"
#include "models/image_copy.hpp"
#include "models/image_source.hpp"
#include "models/shoebox_room.hpp"
#include "scene/room/image_sources.hpp"
#include "support/test_report.hpp"

using namespace grms;

namespace
{
constexpr int ORDER = 3;
constexpr double ROUNDING = 1e-6; // m, positions compared after rounding

using Key = std::tuple<long, long, long>;

Key key_of(const Vector3& p)
{
    return {std::lround(p.x / ROUNDING), std::lround(p.y / ROUNDING), std::lround(p.z / ROUNDING)};
}

int order_of(const ImageSource& image)
{
    int order = 0;
    for (const int hits : image.hits)
        order += hits;
    return order;
}

// mirrors `image` across `face` (the face's plane, unfolded where the image already stands)
ImageSource mirrored(const ImageSource& image, const ShoeboxRoom& room, std::size_t face)
{
    const std::size_t axis = face / 2;
    const std::array<double, rooms::AXES> size{room.size.x, room.size.y, room.size.z};
    std::array<double, rooms::AXES> p{image.position.x, image.position.y, image.position.z};
    // the copy of the room the image stands in, and that copy's plane which stands for `face`
    const double copy = std::floor(p[axis] / size[axis]);
    const bool copy_mirrored = std::fmod(std::fabs(copy), 2.0) == 1.0;
    const bool high = (face % 2 == 1) != copy_mirrored;
    const double plane = (copy + (high ? 1.0 : 0.0)) * size[axis];
    p[axis] = 2.0 * plane - p[axis];
    ImageSource out = image;
    out.position = {p[0], p[1], p[2]};
    out.mirrored[axis] = !out.mirrored[axis];
    ++out.hits[face];
    return out;
}

// every image reached by mirroring the source across the faces, one after another, up to ORDER reflections
std::map<Key, ImageSource> mirrored_up_to_order(const ShoeboxRoom& room, const Vector3& source)
{
    std::map<Key, ImageSource> found;
    std::vector<ImageSource> generation{ImageSource{source, {}, {}, {}}};
    found.emplace(key_of(source), generation.front());
    for (int order = 1; order <= ORDER; ++order)
    {
        std::vector<ImageSource> next;
        for (const ImageSource& image : generation)
            for (std::size_t face = 0; face < rooms::FACES; ++face)
            {
                const ImageSource child = mirrored(image, room, face);
                if (found.emplace(key_of(child.position), child).second)
                    next.push_back(child);
            }
        generation = next;
    }
    return found;
}

double distance(const Vector3& a, const Vector3& b)
{
    return std::sqrt((a.x - b.x) * (a.x - b.x) + (a.y - b.y) * (a.y - b.y) + (a.z - b.z) * (a.z - b.z));
}
} // namespace

int main()
{
    test::TestReport report("image_sources");
    ShoeboxRoom room;
    room.size = {7.0, 5.0, 3.0};
    const Vector3 source{2.0, 1.5, 1.2}, listener{5.0, 3.5, 1.7};

    const std::vector<ImageSource> images = ImageSources::within(room, source, listener, 60.0);
    report.expect(!images.empty() && order_of(images.front()) == 0 &&
                      distance(images.front().position, source) == 0.0,
                  "the direct sound comes first, from the source itself");

    bool nearest_first = true;
    for (std::size_t i = 1; i < images.size(); ++i)
        nearest_first = nearest_first &&
                        distance(images[i - 1].position, listener) <= distance(images[i].position, listener);
    report.expect(nearest_first, "the images come nearest first");

    // the same images as mirroring face after face, up to the third reflection, with the same faces met
    const std::map<Key, ImageSource> expected = mirrored_up_to_order(room, source);
    std::size_t low_order = 0;
    bool same = true;
    for (const ImageSource& image : images)
    {
        if (order_of(image) > ORDER)
            continue;
        ++low_order;
        const auto it = expected.find(key_of(image.position));
        same = same && it != expected.end() && it->second.hits == image.hits && it->second.mirrored == image.mirrored;
    }
    report.expect(same && low_order == expected.size(),
                  "up to the third reflection, the images are the source mirrored face after face (" +
                      std::to_string(low_order) + " images, " + std::to_string(expected.size()) + " mirrored)");

    // first order: one image behind each face, one face met
    bool first_order = true;
    for (std::size_t face = 0; face < rooms::FACES; ++face)
    {
        const ImageSource behind = mirrored(ImageSource{source, {}, {}, {}}, room, face);
        const auto it = std::ranges::find_if(images, [&](const ImageSource& image) {
            return key_of(image.position) == key_of(behind.position);
        });
        first_order = first_order && it != images.end() && order_of(*it) == 1 && it->hits[face] == 1;
    }
    report.expect(first_order, "one first-order image behind each of the six faces");

    // each image stands where its copy of the room puts the source, and no two share a copy
    const std::array<double, rooms::AXES> size{room.size.x, room.size.y, room.size.z};
    const std::array<double, rooms::AXES> from{source.x, source.y, source.z};
    std::set<std::array<int, rooms::AXES>> copies;
    bool placed = true;
    for (const ImageSource& image : images)
    {
        const std::array<double, rooms::AXES> at{image.position.x, image.position.y, image.position.z};
        for (std::size_t a = 0; a < rooms::AXES; ++a)
        {
            const int k = image.copy.index[a];
            const double place = k * size[a] + (k % 2 != 0 ? size[a] - from[a] : from[a]);
            placed = placed && std::fabs(at[a] - place) < ROUNDING && image.mirrored[a] == (k % 2 != 0);
        }
        copies.insert(image.copy.index);
    }
    report.expect(placed && copies.size() == images.size() && images.front().copy == ImageCopy{},
                  "each image stands in its copy of the room, one image per copy, the direct sound in the room itself");

    // the bound: never fewer than the images of any source and listener in the room, here placed on a grid (corners
    // included)
    bool bounded = true;
    std::size_t most = 0;
    constexpr double REACH = 25.0;
    const std::size_t bound = ImageSources::bound(room, REACH);
    for (int i = 0; i <= 2; ++i)
        for (int j = 0; j <= 2; ++j)
            for (int k = 0; k <= 2; ++k)
            {
                const Vector3 at{i * room.size.x / 2.0, j * room.size.y / 2.0, k * room.size.z / 2.0};
                const Vector3 far{room.size.x - at.x, room.size.y - at.y, room.size.z - at.z};
                const std::size_t count = ImageSources::within(room, at, far, REACH).size();
                most = std::max(most, count);
                bounded = bounded && count <= bound;
            }
    report.expect(bounded, "within 25 m, no placement has more images than the bound (" + std::to_string(most) +
                               " at most, bound " + std::to_string(bound) + ")");

    // far away, as many images as rooms fit in the sphere: 4 pi R^3 / (3 V)
    const double radius = 60.0;
    const double volume = room.size.x * room.size.y * room.size.z;
    const double expected_count = 4.0 * std::numbers::pi * radius * radius * radius / (3.0 * volume);
    report.expect_near(static_cast<double>(images.size()), expected_count, 0.02,
                       "within 60 m, as many images as rooms fit in the sphere");
    return report.finish();
}
