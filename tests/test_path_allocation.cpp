// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// The scene's paths go to the most energetic reflections, whichever source they come from: each source keeps its
// direct sound, even past the budget; then the next image carrying the most takes the next path, each source's paths
// staying its nearest images; a source refused takes no more while the others go on; equal energies go to the source
// listed first; a source with no image takes nothing.
#include <cstddef>
#include <vector>

#include "scene/path_allocation.hpp"
#include "support/test_report.hpp"

using namespace grms;

int main()
{
    test::TestReport report("path_allocation");
    // a near source and a far one: images nearest first, their energies falling with the walls met
    const std::vector<std::vector<double>> scene{{1.0, 0.5, 0.4, 0.3, 0.05}, {0.2, 0.1, 0.09, 0.01}};

    using Counts = std::vector<std::size_t>;
    report.expect(PathAllocation::allocate(scene, 5) == Counts{4, 1},
                  "the most energetic reflections first: the near source's 0.5, 0.4, 0.3");
    report.expect(PathAllocation::allocate(scene, 7) == Counts{4, 3},
                  "then the far source's 0.1 and 0.09, before the near one's 0.05");
    report.expect(PathAllocation::allocate(scene, 1) == Counts{1, 1}, "each source keeps its direct sound");
    report.expect(PathAllocation::allocate(scene, 100) == Counts{5, 4}, "a budget past every image keeps them all");

    const auto two_at_most = [](const Counts& counts, std::size_t s) { return s != 0 || counts[0] < 2; };
    report.expect(PathAllocation::allocate(scene, 5, two_at_most) == Counts{2, 3},
                  "a source refused takes no more, while the others go on");

    const std::vector<std::vector<double>> equal{{1.0, 0.5}, {1.0, 0.5}, {}};
    report.expect(PathAllocation::allocate(equal, 3) == Counts{2, 1, 0},
                  "equal energies go to the source listed first; a source with no image takes nothing");
    return report.finish();
}
