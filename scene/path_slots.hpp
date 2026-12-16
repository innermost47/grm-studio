// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// Which of a source's prepared paths plays which image, on the audio thread (scene/scene_source.hpp). An image is
// named by its copy of the room (models/image_copy.hpp): from one design to the next, it keeps its slot, so that a
// moving source or listener glides each reflection's delay (its Doppler shift) instead of swapping reflections. A new
// image takes a free slot; a slot whose image is gone is let go, and freed once its path has fallen silent. The
// images are found through an open-addressing table, twice as large as the slots, rebuilt at each design.
// prepare() allocates; the rest allocates nothing.
#pragma once

#include <algorithm>
#include <bit>
#include <cstddef>
#include <cstdint>
#include <span>
#include <vector>

#include "models/image_copy.hpp"
#include "models/source_path.hpp"

namespace grms
{
class PathSlots
{
public:
    void prepare(std::size_t capacity)
    {
        images_.assign(capacity, {});
        state_.assign(capacity, State::free);
        seen_.assign(capacity, false);
        free_.clear();
        free_.reserve(capacity);
        for (std::size_t slot = capacity; slot > 0; --slot) // the first slots are taken first
            free_.push_back(slot - 1);
        table_.assign(std::bit_ceil(2 * capacity + 1), EMPTY);
    }

    // a new design's paths, nearest first: each image keeps its slot (keep(path, slot)), or takes a free one
    // (enter(path, slot), false when it cannot play there after all), or is left out when none is free; a slot whose image the design no longer has is let go
    // (leave(slot))
    template <class Keep, class Enter, class Leave>
    void assign(std::span<const SourcePath> paths, Keep&& keep, Enter&& enter, Leave&& leave)
    {
        index();
        for (std::size_t p = 0; p < paths.size(); ++p)
        {
            const ImageCopy& image = paths[p].image;
            const std::size_t found = find(image);
            if (found != NONE)
            {
                state_[found] = State::playing;
                seen_[found] = true;
                keep(p, found);
                continue;
            }
            if (free_.empty())
                continue;
            const std::size_t slot = free_.back();
            free_.pop_back();
            images_[slot] = image;
            if (!enter(p, slot)) // no path to play it: the slot stays free
            {
                free_.push_back(slot);
                continue;
            }
            state_[slot] = State::playing;
            seen_[slot] = true;
            insert(slot);
        }
        for (std::size_t slot = 0; slot < state_.size(); ++slot)
            if (state_[slot] == State::playing && !seen_[slot])
            {
                state_[slot] = State::leaving;
                leave(slot);
            }
    }

    // every slot free, as prepared
    void clear()
    {
        std::fill(state_.begin(), state_.end(), State::free);
        free_.clear();
        for (std::size_t slot = state_.size(); slot > 0; --slot)
            free_.push_back(slot - 1);
    }

    std::size_t capacity() const { return state_.size(); }
    bool occupied(std::size_t slot) const { return state_[slot] != State::free; }
    bool leaving(std::size_t slot) const { return state_[slot] == State::leaving; }
    const ImageCopy& image(std::size_t slot) const { return images_[slot]; }

    // a slot let go whose path has fallen silent
    void release(std::size_t slot)
    {
        state_[slot] = State::free;
        free_.push_back(slot);
    }

private:
    enum class State : std::uint8_t
    {
        free,
        playing,
        leaving,
    };

    static constexpr std::size_t NONE = static_cast<std::size_t>(-1);
    static constexpr std::uint32_t EMPTY = UINT32_MAX;

    // the table holds every occupied slot, none seen yet by the design
    void index()
    {
        std::fill(table_.begin(), table_.end(), EMPTY);
        for (std::size_t slot = 0; slot < state_.size(); ++slot)
        {
            seen_[slot] = false;
            if (state_[slot] != State::free)
                insert(slot);
        }
    }

    std::size_t start(const ImageCopy& image) const
    {
        std::uint64_t h = 0xcbf29ce484222325ull; // FNV-1a's 64-bit constants, one index at a time
        for (const int k : image.index)
            h = (h ^ static_cast<std::uint32_t>(k)) * 0x100000001b3ull;
        return static_cast<std::size_t>(h) & (table_.size() - 1);
    }

    void insert(std::size_t slot)
    {
        std::size_t at = start(images_[slot]);
        while (table_[at] != EMPTY)
            at = (at + 1) & (table_.size() - 1);
        table_[at] = static_cast<std::uint32_t>(slot);
    }

    std::size_t find(const ImageCopy& image) const
    {
        for (std::size_t at = start(image); table_[at] != EMPTY; at = (at + 1) & (table_.size() - 1))
            if (images_[table_[at]] == image)
                return table_[at];
        return NONE;
    }

    std::vector<ImageCopy> images_;
    std::vector<State> state_;
    std::vector<bool> seen_;
    std::vector<std::size_t> free_;
    std::vector<std::uint32_t> table_;
};
} // namespace grms
