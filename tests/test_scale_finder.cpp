// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// The makers' scale a hand pan's notes are, and the one a step from it (instruments/handpan/scale_finder.hpp): each
// scale found by its notes and named; a step on gives the next, a step back the one before, round the list; notes no
// scale has step to the first or the last; notes of another count find none.
#include <cstddef>
#include <optional>
#include <vector>

#include "constants/handpan/scales.hpp"
#include "instruments/handpan/scale_finder.hpp"
#include "support/test_report.hpp"

using namespace grms;
using handpan::ScaleFinder;
using handpan::SCALES;

int main()
{
    test::TestReport report("scale_finder");
    bool found = true;
    for (std::size_t s = 0; s < SCALES.size(); ++s)
        found = found && ScaleFinder::index(SCALES[s].notes()) == s &&
                ScaleFinder::name(SCALES[s].notes()) == SCALES[s].name;
    report.expect(found, "each scale found by its notes, and named");

    const std::size_t last = SCALES.size() - 1;
    report.expect(ScaleFinder::stepped(SCALES[0].notes(), 1) == SCALES[1].notes() &&
                      ScaleFinder::stepped(SCALES[1].notes(), -1) == SCALES[0].notes(),
                  "a step on: the next scale; a step back: the one before");
    report.expect(ScaleFinder::stepped(SCALES[last].notes(), 1) == SCALES[0].notes() &&
                      ScaleFinder::stepped(SCALES[0].notes(), -1) == SCALES[last].notes(),
                  "round the list at either end");

    std::vector<int> custom = SCALES[0].notes();
    ++custom.back();
    report.expect(!ScaleFinder::index(custom) && ScaleFinder::name(custom).empty() &&
                      ScaleFinder::stepped(custom, 1) == SCALES[0].notes() &&
                      ScaleFinder::stepped(custom, -1) == SCALES[last].notes(),
                  "notes no scale has: no name, a step on to the first, back to the last");

    std::vector<int> fewer = SCALES[0].notes();
    fewer.pop_back();
    report.expect(ScaleFinder::stepped(fewer, 1) == std::nullopt, "notes of another count: no scale to step to");
    return report.finish();
}
