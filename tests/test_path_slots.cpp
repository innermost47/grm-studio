// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// A source's paths follow their images (scene/path_slots.hpp): from one design to the next, an image keeps its slot;
// a new one takes a free slot, never one still fading out; an image gone is let go, its slot free again only once
// released; with more images than slots, the nearest (the first listed) play; an image coming back while its slot
// fades out takes it again; an image no path can play (the scene's pool empty) leaves its slot free.
#include <cstddef>
#include <string>
#include <vector>

#include "models/image_copy.hpp"
#include "models/source_path.hpp"
#include "scene/path_slots.hpp"
#include "support/test_report.hpp"

using namespace grms;

namespace
{
struct Outcome
{
    std::vector<std::size_t> kept, entered, left; // the slot of each path kept or entered, the slots let go
    std::vector<std::size_t> slot_of;            // by path; NONE when left out
};

constexpr std::size_t NONE = static_cast<std::size_t>(-1);

SourcePath path(int x, int y, int z)
{
    SourcePath p;
    p.image.index = {x, y, z};
    return p;
}

// each image entering plays, up to `playable` of them (the pool's paths left)
Outcome assign(PathSlots& slots, const std::vector<SourcePath>& paths, std::size_t playable = NONE)
{
    Outcome out;
    out.slot_of.assign(paths.size(), NONE);
    slots.assign(
        paths,
        [&](std::size_t p, std::size_t slot) {
            out.kept.push_back(slot);
            out.slot_of[p] = slot;
        },
        [&](std::size_t p, std::size_t slot) {
            if (out.entered.size() == playable)
                return false;
            out.entered.push_back(slot);
            out.slot_of[p] = slot;
            return true;
        },
        [&](std::size_t slot) { out.left.push_back(slot); });
    return out;
}
} // namespace

int main()
{
    test::TestReport report("path_slots");
    PathSlots slots;
    slots.prepare(4);
    const SourcePath a = path(0, 0, 0), b = path(1, 0, 0), c = path(-1, 0, 0), d = path(0, 0, 1), e = path(0, -2, 1);

    const Outcome first = assign(slots, {a, b, c});
    report.expect(first.entered == std::vector<std::size_t>{0, 1, 2} && first.kept.empty() && first.left.empty(),
                  "the first images take the first slots, in their order");

    // the listener moved: c is now nearer than b, a is gone, d comes
    const Outcome second = assign(slots, {c, b, d});
    report.expect(second.slot_of == std::vector<std::size_t>{2, 1, 3},
                  "each image keeps its slot whatever its rank; a new one takes a free slot, not one fading out");
    report.expect(second.left == std::vector<std::size_t>{0} && slots.leaving(0) && slots.occupied(0),
                  "the slot of an image gone is let go, still occupied while it fades out");

    // a full house: e finds no free slot while slot 0 fades out
    const Outcome third = assign(slots, {c, b, d, e});
    report.expect(third.slot_of[3] == NONE && third.entered.empty(),
                  "with no free slot, the farthest image is left out");

    // slot 0 has fallen silent: e takes it
    slots.release(0);
    const Outcome fourth = assign(slots, {c, b, d, e});
    report.expect(fourth.slot_of == std::vector<std::size_t>{2, 1, 3, 0} && slots.image(0) == e.image,
                  "a released slot is free again");

    // d leaves, then comes back before its path has fallen silent: it takes its slot again
    assign(slots, {c, b, e});
    const Outcome back = assign(slots, {c, b, e, d});
    report.expect(back.slot_of[3] == 3 && !slots.leaving(3), "an image coming back takes its fading slot again");

    // many images, few collisions or many: every image found again in its slot
    PathSlots many;
    many.prepare(500);
    std::vector<SourcePath> grid;
    for (int x = -5; x < 5; ++x)
        for (int y = -5; y < 5; ++y)
            for (int z = -2; z < 3; ++z)
                grid.push_back(path(x, y, z));
    const Outcome placed = assign(many, grid);
    std::vector<SourcePath> reversed(grid.rbegin(), grid.rend());
    const Outcome found = assign(many, reversed);
    bool same = found.kept.size() == grid.size() && found.entered.empty();
    for (std::size_t p = 0; p < grid.size() && same; ++p)
        same = found.slot_of[grid.size() - 1 - p] == placed.slot_of[p];
    report.expect(same, "500 images, listed in reverse: each one found again in its slot");

    PathSlots short_of_paths;
    short_of_paths.prepare(4);
    const Outcome one = assign(short_of_paths, {a, b, c}, 1);
    const bool left_free = !short_of_paths.occupied(1) && !short_of_paths.occupied(2);
    const Outcome later = assign(short_of_paths, {a, b, c});
    report.expect(one.slot_of == std::vector<std::size_t>{0, NONE, NONE} && left_free &&
                      later.slot_of == std::vector<std::size_t>{0, 1, 2},
                  "an image no path can play leaves its slot free, taken by the next design");
    return report.finish();
}
