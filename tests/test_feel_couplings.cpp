// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// The Feel's couplings, common to every instrument: a recipe following another lane moves as that lane moves away
// from its neutral value, times the link (the other way when negative), follows it when it is drawn on or written
// again, through a chain whatever order its recipes were applied in; a value drawn by hand on the follower stays; two
// lanes following each other over the same knots are refused (nothing changed), over different spans accepted; a lane
// following itself, or one that is not there, refused; a part read with a cycle does not fit. The didgeridoo's
// breath pushed by its calls.
#include <cmath>
#include <cstddef>
#include <vector>

#include "constants/feel.hpp"
#include "instruments/didgeridoo/didgeridoo_feel.hpp"
#include "instruments/didgeridoo/part_performance.hpp"
#include "modules/feel/common_shapes.hpp"
#include "modules/feel/feel_editor.hpp"
#include "modules/feel/feel_part.hpp"
#include "support/test_report.hpp"

using namespace grms;
using namespace grms::feel;

namespace
{
constexpr std::size_t K = KNOTS_PER_BEAT;

class TestInstrument final : public FeelInstrument
{
public:
    std::string_view kind() const override { return "test"; }
    std::span<const LaneSpec> lanes() const override { return specs_; }
    std::span<const LaneShape> shapes(std::size_t) const override { return CommonShapes::all(); }

private:
    std::vector<LaneSpec> specs_{{"A", 0.0, 1.0, 0.0, LaneMotion::smooth},
                                 {"B", -1.0, 1.0, 0.0, LaneMotion::smooth},
                                 {"C", 0.0, 10.0, 0.0, LaneMotion::smooth}};
};

const TestInstrument INSTRUMENT;

LaneRecipe recipe(std::size_t lane, const char* shape, double end = 1.0, std::optional<std::size_t> source = {},
                  double link = 1.0)
{
    LaneRecipe r;
    r.lane = lane;
    r.shape = shape;
    r.end = end;
    r.source = source;
    r.link = link;
    return r;
}

FeelLanes bar() { return FeelPart::blank(INSTRUMENT.lanes(), 4.0); }

bool apply(FeelLanes& lanes, const LaneRecipe& r, std::size_t from = 0, std::size_t count = 4 * K)
{
    return FeelEditor::apply(lanes, INSTRUMENT, {}, r, from, count);
}

void check_following(test::TestReport& report)
{
    // B starts at its neutral value (halfway along its range) and moves with A's departure from A's neutral (0)
    FeelLanes lanes = bar();
    apply(lanes, recipe(0, "Rise"));
    apply(lanes, recipe(1, "Flat", 0.5, 0, 0.5));
    report.expect(lanes.knots[1][0] == 0.0 && std::fabs(lanes.knots[1][2 * K] - lanes.knots[0][2 * K]) < 1e-12,
                  "a lane following another moves as it moves away from its neutral value, times the link");
    FeelLanes mirrored = bar();
    apply(mirrored, recipe(0, "Rise"));
    apply(mirrored, recipe(1, "Flat", 0.5, 0, -0.5));
    report.expect(std::fabs(mirrored.knots[1][2 * K] + mirrored.knots[0][2 * K]) < 1e-12,
                  "the other way, at a negative link");

    FeelEditor::draw(lanes, INSTRUMENT, 0, 5, std::vector<double>{0.75});
    report.expect(std::fabs(lanes.knots[1][5] - 0.75) < 1e-12, "drawn on, the lane followed carries its follower");
    apply(lanes, recipe(0, "Flat"));
    report.expect(std::fabs(lanes.knots[1][100] - 1.0) < 1e-12 && std::fabs(lanes.knots[1][5] - 0.75) < 1e-12,
                  "written again, too (what was drawn on it by hand kept)");
    FeelEditor::draw(lanes, INSTRUMENT, 1, 7, std::vector<double>{-0.25});
    apply(lanes, recipe(0, "Fall"));
    report.expect(lanes.knots[1][7] == -0.25, "a value drawn by hand on the follower stays");

    FeelLanes chain = bar();
    apply(chain, recipe(2, "Flat", 0.0, 1, 1.0));
    apply(chain, recipe(1, "Flat", 0.5, 0, 0.5));
    apply(chain, recipe(0, "Rise"));
    report.expect(std::fabs(chain.knots[2][2 * K] - 5.0 * chain.knots[0][2 * K]) < 1e-9,
                  "through a chain, whatever order its recipes came in");
}

void check_cycles(test::TestReport& report)
{
    FeelLanes lanes = bar();
    apply(lanes, recipe(1, "Rise", 1.0, 0), 0, 2 * K);
    const FeelLanes before = lanes;
    report.expect(!apply(lanes, recipe(0, "Flat", 1.0, 1), K, 2 * K) && lanes == before,
                  "two lanes following each other over the same knots: refused, nothing changed");
    report.expect(apply(lanes, recipe(0, "Flat", 1.0, 1), 2 * K, 2 * K), "over different spans: accepted");
    report.expect(!apply(lanes, recipe(0, "Flat", 1.0, 0)) && !apply(lanes, recipe(0, "Flat", 1.0, 7)),
                  "a lane following itself, or one that is not there: refused");
    FeelLanes read = lanes;
    read.zones.back().first = K;
    report.expect(FeelPart::fits(lanes, INSTRUMENT.lanes()) && !FeelPart::fits(read, INSTRUMENT.lanes()),
                  "a part read with a cycle does not fit");
}

void check_didgeridoo(test::TestReport& report)
{
    using namespace grms::didgeridoo;
    const DidgeridooFeel didgeridoo;
    DidgeridooPart part = DidgeridooLanes::blank("Calls", {}, 1);
    LaneRecipe calls;
    calls.lane = DidgeridooLanes::voice;
    calls.shape = "Barks";
    FeelEditor::apply(part.lanes, didgeridoo, part.signature, calls, 0, 4 * K);
    LaneRecipe pushed;
    pushed.lane = DidgeridooLanes::breath;
    pushed.shape = "Flat";
    pushed.end = 0.5; // the player's own breath
    pushed.source = DidgeridooLanes::voice;
    pushed.link = 0.15;
    report.expect(FeelEditor::apply(part.lanes, didgeridoo, part.signature, pushed, 0, 4 * K),
                  "the breath following the voice");
    const auto& breath = part.lanes.knots[DidgeridooLanes::breath];
    report.expect(std::fabs(breath[K + 9] - 1.3) < 0.01 && breath[K + K / 2] == 1.0,
                  "pushed with each bark, the player's own between them");
    const PartPerformance performance(part, {1000.0, 70.0, 1.6});
    report.expect(performance.at(1.18, 0.5).pressure > performance.at(1.6, 0.5).pressure,
                  "played: the breath pushed into the call");
}
} // namespace

int main()
{
    test::TestReport report("feel_couplings");
    check_following(report);
    check_cycles(report);
    check_didgeridoo(report);
    return report.finish();
}
