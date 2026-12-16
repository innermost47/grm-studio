// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// The scene's pool of paths (scene/path_pool.hpp): every path taken once and no more, none when all play; a path given
// back is free again, and forgotten: set again, it plays its new response at once instead of gliding from the old
// one; four threads taking and giving back at once never share a path.
#include <algorithm>
#include <atomic>
#include <cstddef>
#include <optional>
#include <thread>
#include <vector>

#include "kit/delay_line.hpp"
#include "models/path_response.hpp"
#include "scene/path_pool.hpp"
#include "support/test_report.hpp"

using namespace grms;

namespace
{
constexpr double RATE = 48000.0;
constexpr int BLOCK = 128;

PathResponse response(double delay)
{
    PathResponse r;
    r.delay = delay;
    r.left = {1.0f};
    r.right = {0.5f};
    return r;
}
} // namespace

int main()
{
    test::TestReport report("path_pool");
    PathPool pool;
    pool.prepare(RATE, 70); // more than a word of bits, and a part of one
    std::vector<bool> seen(70, false);
    bool unique = true;
    for (std::size_t i = 0; i < 70; ++i)
    {
        const std::optional<std::size_t> taken = pool.take();
        unique = unique && taken && *taken < 70 && !seen[*taken];
        if (taken)
            seen[*taken] = true;
    }
    report.expect(unique && !pool.take() && pool.taken() == 70, "every path taken once, none left once all play");

    pool[5].set(response(100.0));
    pool[5].set(response(140.0)); // gliding when given back
    pool.give_back(5);
    const std::optional<std::size_t> again = pool.take();
    report.expect(again == 5 && pool.taken() == 70, "a path given back is free again");
    // forgotten: set again, it plays as a path never set does, bit for bit
    BinauralPath fresh;
    fresh.prepare(RATE);
    pool[5].set(response(300.0));
    fresh.set(response(300.0));
    DelayLine history;
    history.prepare(BinauralPath::history(RATE, 0.01, BLOCK));
    std::vector<float> sound(BLOCK), reused_left(BLOCK), reused_right(BLOCK), fresh_left(BLOCK), fresh_right(BLOCK);
    for (int n = 0; n < BLOCK; ++n)
        sound[static_cast<std::size_t>(n)] = static_cast<float>(n % 7) - 3.0f;
    bool same = true;
    for (int block = 0; block < 8; ++block)
    {
        history.write(sound.data(), BLOCK);
        std::fill(reused_left.begin(), reused_left.end(), 0.0f);
        std::fill(reused_right.begin(), reused_right.end(), 0.0f);
        std::fill(fresh_left.begin(), fresh_left.end(), 0.0f);
        std::fill(fresh_right.begin(), fresh_right.end(), 0.0f);
        pool[5].render(history, reused_left.data(), reused_right.data(), BLOCK);
        fresh.render(history, fresh_left.data(), fresh_right.data(), BLOCK);
        same = same && reused_left == fresh_left && reused_right == fresh_right;
    }
    report.expect(same, "a path given back is forgotten: set again, it plays as a path never set, bit for bit");

    PathPool shared;
    shared.prepare(RATE, 128);
    std::atomic<bool> clash{false};
    std::vector<std::atomic<int>> holders(128);
    std::vector<std::thread> threads;
    for (int t = 0; t < 4; ++t)
        threads.emplace_back([&] {
            for (int round = 0; round < 20000; ++round)
                if (const std::optional<std::size_t> path = shared.take())
                {
                    if (holders[*path].fetch_add(1) != 0)
                        clash = true;
                    holders[*path].fetch_sub(1);
                    shared.give_back(*path);
                }
        });
    for (std::thread& t : threads)
        t.join();
    report.expect(!clash && shared.taken() == 0, "four threads taking and giving back never share a path");
    return report.finish();
}
