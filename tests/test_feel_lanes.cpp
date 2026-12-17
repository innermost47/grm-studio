// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// The Feel every instrument shares (modules/feel): a blank part plays its lanes' neutral values; lanes made longer
// carry on what is written, as the part loops it, shorter ones are cut; lanes read for another instrument, or out of
// their values, do not fit. A smooth lane passes through its knots, never beyond two neighbours, and joins its last
// knot to its first as any two; a held lane holds each knot; a gated lane bends smoothly while it sounds and enters or
// leaves silence at a knot, at once. The edges of a held or gated lane are where it changes, looping: how long since,
// how long until; a smooth lane has none. The monotone cubic's looping form agrees with its held form inside.
#include <cmath>
#include <vector>

#include "constants/feel.hpp"
#include "kit/monotone_cubic.hpp"
#include "modules/feel/feel_curve.hpp"
#include "modules/feel/feel_edges.hpp"
#include "modules/feel/feel_part.hpp"
#include "support/test_report.hpp"

namespace
{
using namespace grms;
using namespace grms::feel;

const std::vector<LaneSpec> SPECS{{"Smooth", 0.0, 1.0, 0.5, LaneMotion::smooth},
                                  {"Held", 0.0, 1.0, 0.0, LaneMotion::held},
                                  {"Gated", 0.0, 2.0, 1.0, LaneMotion::gated}};

void check_part(test::TestReport& report)
{
    const FeelLanes blank = FeelPart::blank(SPECS, 2.0);
    report.expect(blank.knots.size() == 3 && blank.knots[0].size() == 2 * KNOTS_PER_BEAT &&
                      blank.knots[0].front() == 0.5 && blank.knots[1].back() == 0.0 && blank.knots[2][7] == 1.0,
                  "a blank part: each lane at its neutral value, KNOTS_PER_BEAT knots a beat");
    report.expect(FeelPart::beats(blank) == 2.0, "its length in beats");

    FeelLanes written = FeelPart::blank(SPECS, 1.0);
    for (std::size_t k = 0; k < written.knots[0].size(); ++k)
        written.knots[0][k] = static_cast<double>(k) / static_cast<double>(written.knots[0].size());
    const FeelLanes longer = FeelPart::resized(written, 2.5);
    bool carried = longer.knots[0].size() == FeelPart::knot_count(2.5);
    for (std::size_t k = 0; k < longer.knots[0].size(); ++k)
        carried = carried && longer.knots[0][k] == written.knots[0][k % written.knots[0].size()];
    report.expect(carried, "lengthened, the lanes carry on what is written, as the part loops it");
    const FeelLanes shorter = FeelPart::resized(written, 0.5);
    report.expect(shorter.knots[0].size() == FeelPart::knot_count(0.5) &&
                      shorter.knots[0].back() == written.knots[0][shorter.knots[0].size() - 1],
                  "shortened, what lies past the end is cut");

    report.expect(FeelPart::fits(written, SPECS), "lanes written for an instrument fit it");
    report.expect(!FeelPart::fits(written, std::vector<LaneSpec>(SPECS.begin(), SPECS.end() - 1)),
                  "not another instrument with other lanes");
    FeelLanes beyond = written;
    beyond.knots[1][3] = 1.5;
    FeelLanes ragged = written;
    ragged.knots[2].pop_back();
    report.expect(!FeelPart::fits(beyond, SPECS) && !FeelPart::fits(ragged, SPECS),
                  "nor a knot beyond its lane's values, nor lanes of unequal lengths");
}

void check_curves(test::TestReport& report)
{
    const std::vector<double> knots{0.2, 0.9, 0.4, 0.4, 0.0, 0.7};
    bool through = true, bounded = true;
    for (std::size_t k = 0; k < knots.size(); ++k)
    {
        through = through && FeelCurve::at(knots, SPECS[0], static_cast<double>(k)) == knots[k];
        for (double t = 0.05; t < 1.0; t += 0.05)
        {
            const double v = FeelCurve::at(knots, SPECS[0], static_cast<double>(k) + t);
            const double a = knots[k], b = knots[(k + 1) % knots.size()];
            bounded = bounded && v >= std::min(a, b) - 1e-12 && v <= std::max(a, b) + 1e-12;
        }
    }
    report.expect(through, "a smooth lane passes through its knots");
    report.expect(bounded, "never beyond two neighbours, the last joining the first");
    report.expect(FeelCurve::at(knots, SPECS[0], 6.5) == FeelCurve::at(knots, SPECS[0], 0.5) &&
                      FeelCurve::at(knots, SPECS[0], -0.5) == FeelCurve::at(knots, SPECS[0], 5.5),
                  "it loops with the part, both ways");
    const double h = 1e-6;
    const double left = (FeelCurve::at(knots, SPECS[0], 6.0) - FeelCurve::at(knots, SPECS[0], 6.0 - h)) / h;
    const double right = (FeelCurve::at(knots, SPECS[0], 6.0 + h) - FeelCurve::at(knots, SPECS[0], 6.0)) / h;
    report.expect(std::fabs(left - right) < 1e-3, "no corner where the part loops");
    bool same = true;
    for (double x = 1.0; x < 4.0; x += 0.125)
        same = same && std::fabs(MonotoneCubic::periodic(knots, x) - MonotoneCubic::at(knots, x)) < 1e-15;
    report.expect(same, "the looping cubic = the held one, away from the ends");

    report.expect(FeelCurve::at(knots, SPECS[1], 1.99) == 0.9 && FeelCurve::at(knots, SPECS[1], 2.0) == 0.4,
                  "a held lane holds each knot until the next");

    const std::vector<double> breath{1.0, 1.5, 0.0, 0.0, 1.2, 1.0};
    report.expect(FeelCurve::at(breath, SPECS[2], 1.5) == 1.5 && FeelCurve::at(breath, SPECS[2], 1.999) == 1.5 &&
                      FeelCurve::at(breath, SPECS[2], 2.0) == 0.0,
                  "a gated lane falls silent at a knot, at once");
    report.expect(FeelCurve::at(breath, SPECS[2], 3.999) == 0.0 && FeelCurve::at(breath, SPECS[2], 4.0) == 1.2,
                  "and sounds again at a knot, at once");
    const double sounding = FeelCurve::at(breath, SPECS[2], 0.5);
    report.expect(sounding > 1.0 && sounding < 1.5, "smooth while it sounds");
    const double after_silence = FeelCurve::at(breath, SPECS[2], 4.5);
    report.expect(after_silence <= 1.2 && after_silence >= 1.0, "never bent towards silence");
}

void check_edges(test::TestReport& report)
{
    FeelLanes lanes = FeelPart::blank(SPECS, 12.0 / KNOTS_PER_BEAT);
    lanes.knots[1] = {0, 0, 1, 1, 1, 0, 0, 0, 0, 0, 0, 0};
    lanes.knots[2] = {1, 1.5, 1, 0, 0, 1, 1, 1, 1, 1, 1, 1};
    lanes.knots[0] = {0, 1, 0, 1, 0, 1, 0, 1, 0, 1, 0, 1};
    const FeelEdges edges(lanes, SPECS);
    report.expect(edges.of(0).empty() && edges.since(0, 3.0) == FeelEdges::NEVER, "a smooth lane has no edge");
    report.expect(edges.of(1).size() == 2 && edges.of(1)[0] == 2.0 && edges.of(1)[1] == 5.0,
                  "a held lane changes where its value does");
    report.expect(edges.of(2).size() == 2 && edges.of(2)[0] == 3.0 && edges.of(2)[1] == 5.0,
                  "a gated lane where it falls silent and sounds again, not where it only bends");
    report.expect(edges.since(1, 3.5) == 1.5 && edges.until(1, 3.5) == 1.5, "since and until an edge");
    report.expect(edges.since(1, 1.0) == 8.0 && edges.until(1, 6.0) == 8.0 && edges.since(1, 13.0) == 8.0,
                  "across the loop");
    FeelLanes still = lanes;
    still.knots[1].assign(12, 1.0);
    report.expect(FeelEdges(still, SPECS).until(1, 4.0) == FeelEdges::NEVER, "a lane that never changes");
}
} // namespace

int main()
{
    test::TestReport report("feel_lanes");
    check_part(report);
    check_curves(report);
    check_edges(report);
    return report.finish();
}
