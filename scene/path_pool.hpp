// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// The paths a scene plays, shared by all its sources (scene/scene_source.hpp): as many as the machine ever plays at
// once (scene/time_budget.hpp), twice over for the ones fading out while others fade in, instead of every image a
// source could have for each source (the memory then grew with the sources: Anthony, 16/12/2026, the room as large as
// the machine). A path is taken and given back by the thread that hears its source, helper threads included: one bit
// a path, set and cleared atomically, never a lock. A path given back is forgotten (as if never set), so whichever
// source takes it next starts it afresh. prepare() allocates; the rest allocates nothing.
#pragma once

#include <atomic>
#include <bit>
#include <cstddef>
#include <cstdint>
#include <memory>
#include <optional>
#include <vector>

#include "scene/listener/binaural_path.hpp"

namespace grms
{
class PathPool
{
public:
    void prepare(double sample_rate, std::size_t paths)
    {
        paths_ = std::vector<BinauralPath>(paths);
        for (BinauralPath& path : paths_)
            path.prepare(sample_rate);
        words_ = (paths + WORD_BITS - 1) / WORD_BITS;
        taken_ = std::make_unique<std::atomic<std::uint64_t>[]>(words_);
        for (std::size_t w = 0; w < words_; ++w)
            taken_[w].store(w + 1 < words_ || paths % WORD_BITS == 0 ? 0 : ~std::uint64_t{0} << (paths % WORD_BITS),
                            std::memory_order_relaxed);
    }

    std::size_t size() const { return paths_.size(); }

    // a free path, now the caller's; none when every path plays
    std::optional<std::size_t> take()
    {
        for (std::size_t w = 0; w < words_; ++w)
        {
            std::uint64_t seen = taken_[w].load(std::memory_order_relaxed);
            while (seen != ~std::uint64_t{0})
            {
                const auto bit = static_cast<std::size_t>(std::countr_one(seen));
                if (taken_[w].compare_exchange_weak(seen, seen | (std::uint64_t{1} << bit), std::memory_order_acquire,
                                                    std::memory_order_relaxed))
                    return w * WORD_BITS + bit;
            }
        }
        return std::nullopt;
    }

    // path `index` given back, forgotten
    void give_back(std::size_t index)
    {
        paths_[index].forget();
        taken_[index / WORD_BITS].fetch_and(~(std::uint64_t{1} << (index % WORD_BITS)), std::memory_order_release);
    }

    // the paths taken now
    std::size_t taken() const
    {
        std::size_t count = 0;
        for (std::size_t w = 0; w < words_; ++w)
            count += static_cast<std::size_t>(std::popcount(taken_[w].load(std::memory_order_relaxed)));
        return count - (words_ * WORD_BITS - paths_.size());
    }

    BinauralPath& operator[](std::size_t index) { return paths_[index]; }

    // every path silent (each keeps the image it plays)
    void silence()
    {
        for (BinauralPath& path : paths_)
            path.silence();
    }

private:
    static constexpr std::size_t WORD_BITS = 64;

    std::vector<BinauralPath> paths_;
    std::unique_ptr<std::atomic<std::uint64_t>[]> taken_; // a bit a path; the bits past the last path always set
    std::size_t words_ = 0;
};
} // namespace grms
