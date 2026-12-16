// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// Whether a scene keeps within the audio thread's time it is given (models/scene_time.hpp). A block of B samples is
// predicted from the machine's cost model (scene/cost_network.hpp): the tail on the audio thread, then each source's
// work, B (source + its paths x path), shared by the threads. T threads that do a share e of what T lone cores would
// end when the work over T e is done, never before the longest source's own (a source is heard by one thread); one
// thread does it all. That, times the margin of the worst blocks over the typical ones, must fit in the share of the
// block's real time left to the scene. The paths given to the sources stop there (scene/path_allocation.hpp). What the
// machine affords follows (Anthony, 16/12/2026: the room as large as the machine): the most sources it hears, each
// along its direct path at least; the load of a number of sources so heard; and the most paths it ever plays at once,
// whatever the sources (their work all paths, shared by every thread: never more, whatever the sources cost).
#pragma once

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <optional>
#include <stdexcept>
#include <vector>

#include "models/scene_time.hpp"

namespace grms
{
class TimeBudget
{
public:
    explicit TimeBudget(const SceneTime& time) : time_(time)
    {
        const MachineCosts& c = time.costs;
        if (!(time.share > 0.0 && time.share <= 1.0))
            throw std::invalid_argument("the scene's share of a block lies in (0, 1]");
        if (c.sample_rate <= 0.0 || c.block <= 0 || c.threads == 0 || !(c.efficiency > 0.0) || c.margin < 1.0 ||
            !(c.model.path.value > 0.0))
            throw std::invalid_argument("the machine's costs were not measured");
        allowed_ = time.share * static_cast<double>(c.block) / c.sample_rate;
    }

    // the real time the scene may take in a block (s)
    double allowed() const { return allowed_; }

    // a bad block's time (s), the sources heard along `counts` paths each, and source `extra` along one more
    double seconds(const std::vector<std::size_t>& counts, std::optional<std::size_t> extra = std::nullopt) const
    {
        const MachineCosts& c = time_.costs;
        const auto block = static_cast<double>(c.block);
        double total = 0.0, longest = 0.0;
        for (std::size_t s = 0; s < counts.size(); ++s)
        {
            const std::size_t paths = counts[s] + (extra == s ? 1 : 0);
            const double work = block * (c.model.source.value + static_cast<double>(paths) * c.model.path.value);
            total += work;
            longest = std::max(longest, work);
        }
        const double shared = c.threads == 1
                                  ? total
                                  : std::max(total / (static_cast<double>(c.threads) * c.efficiency), longest);
        return c.margin * (block * c.model.tail.value + shared);
    }

    // whether source `s` may take one more path, the scene holding `counts` (scene/path_allocation.hpp)
    bool affords(const std::vector<std::size_t>& counts, std::size_t s) const { return seconds(counts, s) <= allowed_; }

    // the share of the scene's time `sources` take, each heard along its direct path only (above 1: too many)
    double load(std::size_t sources) const { return seconds(std::vector<std::size_t>(sources, 1)) / allowed_; }

    // the most sources the scene hears, each along its direct path at least (0: not even one)
    std::size_t most_sources() const
    {
        std::size_t fits = 0, fails = 1;
        while (load(fails) <= 1.0)
        {
            fits = fails;
            fails *= 2;
        }
        while (fails - fits > 1)
        {
            const std::size_t middle = fits + (fails - fits) / 2;
            (load(middle) <= 1.0 ? fits : fails) = middle;
        }
        return fits;
    }

    // the most paths the scene ever plays at once, whatever its sources
    std::size_t most_paths() const
    {
        const MachineCosts& c = time_.costs;
        const auto block = static_cast<double>(c.block);
        const double left = allowed_ / c.margin - block * c.model.tail.value;
        const double threads = c.threads == 1 ? 1.0 : static_cast<double>(c.threads) * c.efficiency;
        return left > 0.0 ? static_cast<std::size_t>(std::floor(left * threads / (block * c.model.path.value))) : 0;
    }

private:
    SceneTime time_;
    double allowed_ = 0.0;
};
} // namespace grms
