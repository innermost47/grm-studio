// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// How many paths each source of a scene is heard along, the budget shared by the whole scene: the most energetic
// reflections first, whichever source they come from (Anthony, 10/12/2026). Each source is heard along its direct
// sound whatever the budget. Then, one path at a time, the source whose next image (its images are listed nearest
// first, scene/room/image_sources.hpp) carries the most energy (scene/listener/path_designer.hpp) takes one more, as
// long as the scene stays within the budget and the source is afforded it (the audio thread's time). A source's paths
// stay its nearest images: the tail takes over where its first image left out arrives
// (scene/room/tail_send_design.hpp). Equal energies go to the source listed first: the same scene, the same paths.
#pragma once

#include <cstddef>
#include <queue>
#include <span>
#include <vector>

namespace grms
{
class PathAllocation
{
public:
    // `energies[s]`: what each image of source s carries, nearest first (its direct sound first); `budget`: the
    // scene's paths at most; afford(counts, s): whether source s may take one more path, the scene holding `counts`.
    // A source refused once takes no more.
    template <class Afford>
    static std::vector<std::size_t> allocate(std::span<const std::vector<double>> energies, std::size_t budget,
                                             Afford&& afford)
    {
        std::vector<std::size_t> counts(energies.size(), 0);
        std::size_t total = 0;
        Candidates next;
        for (std::size_t s = 0; s < energies.size(); ++s)
        {
            if (energies[s].empty())
                continue;
            counts[s] = 1;
            ++total;
            if (energies[s].size() > 1)
                next.push({energies[s][1], s});
        }
        while (!next.empty() && total < budget)
        {
            const std::size_t s = next.top().source;
            next.pop();
            if (!afford(counts, s))
                continue;
            ++counts[s];
            ++total;
            if (counts[s] < energies[s].size())
                next.push({energies[s][counts[s]], s});
        }
        return counts;
    }

    // with the budget alone
    static std::vector<std::size_t> allocate(std::span<const std::vector<double>> energies, std::size_t budget)
    {
        return allocate(energies, budget, [](const std::vector<std::size_t>&, std::size_t) { return true; });
    }

private:
    struct Candidate
    {
        double energy;
        std::size_t source;

        // the most energetic on top; of equal energies, the source listed first
        bool operator<(const Candidate& other) const
        {
            return energy != other.energy ? energy < other.energy : source > other.source;
        }
    };
    using Candidates = std::priority_queue<Candidate>;
};
} // namespace grms
