// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// The delay line gives back what was written: exactly at whole delays, and between samples as third-order Lagrange
// interpolation does, exactly for a cubic (the polynomials it reproduces). A block written at once, read sample by
// sample with each sample's age, gives exactly what writing and reading each sample in turn gives.
#include <algorithm>
#include <cmath>
#include <cstddef>
#include <string>

#include "kit/delay_line.hpp"
#include "support/test_report.hpp"

using namespace grms;

namespace
{
// a cubic in the sample index, small enough for floats to hold it exactly
double cubic(double n) { return 1e-6 * (0.5 * n * n * n - 3.0 * n * n + 2.0 * n + 7.0); }
} // namespace

int main()
{
    test::TestReport report("delay_line");
    DelayLine line;
    line.prepare(64);

    constexpr int WRITTEN = 40;
    for (int n = 0; n < WRITTEN; ++n)
        line.write(static_cast<float>(n));
    bool whole = true;
    for (int d = 1; d < WRITTEN - 2; ++d)
        whole = whole && line.read(static_cast<double>(d)) == static_cast<double>(WRITTEN - 1 - d);
    report.expect(whole, "at a whole delay, the sample written that long ago");

    DelayLine smooth;
    smooth.prepare(64);
    for (int n = 0; n < WRITTEN; ++n)
        smooth.write(static_cast<float>(cubic(n)));
    double worst = 0.0;
    for (double d = 1.0; d < 30.0; d += 0.137)
        worst = std::max(worst, std::fabs(smooth.read(d) - cubic(WRITTEN - 1 - d)));
    report.expect(worst < 1e-8, "between samples, a cubic is read exactly (worst " + std::to_string(worst) + ")");

    // a block written at once, read at gliding delays with each sample's age: the same samples written and read in
    // turn
    constexpr int BLOCK = 24;
    DelayLine in_turn, at_once;
    in_turn.prepare(64);
    at_once.prepare(64);
    float block[BLOCK];
    bool same = true;
    for (int round = 0; round < 3; ++round)
    {
        double turn_reads[BLOCK];
        for (int n = 0; n < BLOCK; ++n)
        {
            block[n] = static_cast<float>(cubic(round * BLOCK + n) + 0.001 * ((n * 7) % 5));
            in_turn.write(block[n]);
            turn_reads[n] = in_turn.read(3.3 + 0.071 * n);
        }
        at_once.write(block, BLOCK);
        for (int n = 0; n < BLOCK; ++n)
            same = same && at_once.read(3.3 + 0.071 * n, static_cast<std::size_t>(BLOCK - 1 - n)) == turn_reads[n];
    }
    report.expect(same,
                  "a block written at once reads, by age, exactly what each sample written and read in turn reads");

    line.clear();
    report.expect(line.read(5.5) == 0.0, "cleared, it is silent");
    return report.finish();
}
