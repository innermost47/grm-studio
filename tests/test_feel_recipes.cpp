// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// The Feel's recipes, common to every instrument: the dice draw by purpose and place, never by order; the meter's
// levels in 4/4 and 6/8; a recipe writes its shape between its start and its end, its time bent, moved by its
// variation (the same twice, another phase another movement), met with what was there by its amount, replacing or
// adding; the zone keeps it; tuned again on its span it keeps what lay under it and what was drawn by hand; reset
// brings its values back; a recipe over part of another cuts it, both sides keeping theirs; baked, the values stay
// without recipes; a recipe that is not one changes nothing; a drawn beat keeps its draw wherever the span starts;
// lanes made shorter cut their zones, overlapping zones do not fit. The didgeridoo's shapes: offered after the common
// ones, the tongue's groove, accents, a breath before each bar, played by its player.
#include <cmath>
#include <cstddef>
#include <vector>

#include "constants/feel.hpp"
#include "instruments/didgeridoo/didgeridoo_feel.hpp"
#include "instruments/didgeridoo/part_performance.hpp"
#include "kit/dice.hpp"
#include "modules/feel/common_shapes.hpp"
#include "modules/feel/feel_editor.hpp"
#include "modules/feel/feel_part.hpp"
#include "modules/feel/meter_levels.hpp"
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
    std::vector<LaneSpec> specs_{{"Force", -1.0, 1.0, 0.0, LaneMotion::smooth},
                                 {"Toggle", 0.0, 1.0, 0.0, LaneMotion::held}};
};

const TestInstrument INSTRUMENT;
const TimeSignature FOUR_FOUR{};

LaneRecipe recipe(const char* shape, double start = 0.0, double end = 1.0, std::size_t lane = 0)
{
    LaneRecipe r;
    r.lane = lane;
    r.shape = shape;
    r.start = start;
    r.end = end;
    return r;
}

FeelLanes bar() { return FeelPart::blank(INSTRUMENT.lanes(), 4.0); }

void check_dice(test::TestReport& report)
{
    const Dice dice(7);
    report.expect(dice.uniform(3, 100, 2) == Dice(7).uniform(3, 100, 2), "a draw is a function of what it is for");
    const double drawn = dice.uniform(3, 100, 2);
    report.expect(drawn != dice.uniform(4, 100, 2) && drawn != dice.uniform(3, 101, 2) &&
                      drawn != dice.uniform(3, 100, 3) && drawn != Dice(8).uniform(3, 100, 2),
                  "another purpose, place, slot or seed, another draw");
    double sum = 0.0, squares = 0.0, low = 1.0, high = 0.0;
    for (int i = 0; i < 20000; ++i)
    {
        const double u = dice.uniform(1, i), n = dice.normal(2, i);
        low = std::min(low, u);
        high = std::max(high, u);
        sum += n;
        squares += n * n;
    }
    report.expect(low >= 0.0 && high < 1.0 && std::fabs(sum / 20000.0) < 0.03 &&
                      std::fabs(squares / 20000.0 - 1.0) < 0.05,
                  "uniform in [0, 1), normal of mean 0 and deviation 1");
}

void check_meter(test::TestReport& report)
{
    report.expect(MeterLevels::of(FOUR_FOUR, 0) == MeterLevels::BAR &&
                      MeterLevels::of(FOUR_FOUR, K) == MeterLevels::BEAT &&
                      MeterLevels::of(FOUR_FOUR, K / 2) == MeterLevels::HALF &&
                      MeterLevels::of(FOUR_FOUR, K / 4) == MeterLevels::QUARTER &&
                      MeterLevels::of(FOUR_FOUR, K / 8) == MeterLevels::FINER &&
                      MeterLevels::of(FOUR_FOUR, 4 * K) == MeterLevels::BAR,
                  "4/4: the bar, its beats, halves, quarters, finer");
    const TimeSignature six_eight{6, 8};
    report.expect(MeterLevels::knots_per_beat(six_eight) == K / 2 &&
                      MeterLevels::of(six_eight, K / 2) == MeterLevels::BEAT &&
                      MeterLevels::of(six_eight, 3 * K) == MeterLevels::BAR &&
                      MeterLevels::of(six_eight, K / 4) == MeterLevels::HALF,
                  "6/8: its beats are eighths, six to the bar");
}

void check_recipe(test::TestReport& report)
{
    FeelLanes lanes = bar();
    report.expect(FeelEditor::apply(lanes, INSTRUMENT, FOUR_FOUR, recipe("Rise"), 0, K + 1), "a recipe applied");
    report.expect(lanes.knots[0][0] == -1.0 && lanes.knots[0][K] == 1.0 && std::fabs(lanes.knots[0][K / 2]) < 1e-12 &&
                      lanes.knots[0][K + 1] == 0.0,
                  "its shape from its start to its end of the lane, nothing beyond its span");
    report.expect(lanes.zones.size() == 1 && lanes.zones[0].recipe == recipe("Rise") && lanes.zones[0].first == 0 &&
                      lanes.zones[0].end() == K + 1,
                  "the zone keeps the recipe");

    FeelLanes bent = bar();
    LaneRecipe late = recipe("Rise");
    late.bend = 1.0;
    FeelEditor::apply(bent, INSTRUMENT, FOUR_FOUR, late, 0, K + 1);
    report.expect(std::fabs(bent.knots[0][K / 2] - (-1.0 + 2.0 * std::pow(0.5, 4.0))) < 1e-12, "its time bent late");

    LaneRecipe varied = recipe("Flat", 0.0, 0.5);
    varied.variation = 1.0;
    FeelLanes a = bar(), b = bar(), c = bar();
    FeelEditor::apply(a, INSTRUMENT, FOUR_FOUR, varied, 0, 4 * K);
    FeelEditor::apply(b, INSTRUMENT, FOUR_FOUR, varied, 0, 4 * K);
    varied.phase = 2.0;
    FeelEditor::apply(c, INSTRUMENT, FOUR_FOUR, varied, 0, 4 * K);
    double most = 0.0;
    for (const double v : a.knots[0])
        most = std::max(most, std::fabs(v));
    report.expect(a.knots == b.knots && a.knots != c.knots, "its variation the same twice, another phase another");
    report.expect(most > 0.05 && most <= 2.0 * VARIATION_SPAN + 1e-12, "moving it within VARIATION_SPAN of the range");

    FeelLanes half = bar();
    LaneRecipe partly = recipe("Flat");
    partly.amount = 0.5;
    FeelEditor::apply(half, INSTRUMENT, FOUR_FOUR, partly, 0, K);
    report.expect(half.knots[0][5] == 0.5, "by its amount, part of the way from what was there");
    FeelLanes added = bar();
    FeelEditor::apply(added, INSTRUMENT, FOUR_FOUR, recipe("Rise"), 0, K + 1);
    LaneRecipe plus = recipe("Flat", 0.0, 0.75);
    plus.mode = RecipeMode::add;
    FeelEditor::apply(added, INSTRUMENT, FOUR_FOUR, plus, 0, K / 2);
    report.expect(added.knots[0][0] == -0.5 && std::fabs(added.knots[0][K / 4] - (-0.5 + 0.5)) < 1e-12 &&
                      added.knots[0][K / 2] == 0.0,
                  "adding, its departure from the neutral value on what was there");

    LaneRecipe wrong = recipe("No such shape");
    FeelLanes untouched = bar();
    LaneRecipe beyond = recipe("Rise", 1.5);
    report.expect(!FeelEditor::apply(untouched, INSTRUMENT, FOUR_FOUR, wrong, 0, K) &&
                      !FeelEditor::apply(untouched, INSTRUMENT, FOUR_FOUR, recipe("Rise"), 4 * K - 2, 3) &&
                      !FeelEditor::apply(untouched, INSTRUMENT, FOUR_FOUR, beyond, 0, K) && untouched == bar(),
                  "a recipe that is not one, or off the part, changes nothing");
}

void check_editing(test::TestReport& report)
{
    FeelLanes lanes = bar();
    FeelEditor::apply(lanes, INSTRUMENT, FOUR_FOUR, recipe("Rise"), 0, K + 1);
    const std::vector<double> drawn{0.9};
    FeelEditor::draw(lanes, INSTRUMENT, 0, 10, drawn);
    LaneRecipe tuned = recipe("Rise");
    tuned.amount = 0.5;
    FeelEditor::apply(lanes, INSTRUMENT, FOUR_FOUR, tuned, 0, K + 1);
    report.expect(lanes.knots[0][10] == 0.9 && lanes.zones.size() == 1 && lanes.zones[0].recipe == tuned,
                  "tuned again on its span: the recipe changed, what was drawn by hand kept");
    report.expect(lanes.knots[0][K] == 0.5, "what lay under it still under it (half of the way from the neutral 0)");
    FeelEditor::reset(lanes, INSTRUMENT, 0, 0, 4 * K);
    report.expect(std::fabs(lanes.knots[0][10] - 0.5 * (-1.0 + 2.0 * 10.0 / K)) < 1e-12 &&
                      !lanes.zones[0].points[10].edit,
                  "reset: the recipe's value back");
    FeelEditor::apply(lanes, INSTRUMENT, FOUR_FOUR, recipe("Flat", 0.0, 0.25), 20, 10);
    report.expect(lanes.zones.size() == 3 && lanes.knots[0][25] == -0.5 &&
                      std::fabs(lanes.knots[0][35] - 0.5 * (-1.0 + 2.0 * 35.0 / K)) < 1e-12,
                  "a recipe over part of another cuts it, both sides keeping theirs");
    const auto before = lanes.knots;
    FeelEditor::bake(lanes, 0, 0, 4 * K);
    report.expect(lanes.zones.empty() && lanes.knots == before, "baked: the values without their recipes");
    FeelEditor::draw(lanes, INSTRUMENT, 0, 3, std::vector<double>{5.0});
    report.expect(lanes.knots[0][3] == 1.0, "a value drawn held within its lane");

    FeelLanes whole = bar(), later = bar();
    FeelEditor::apply(whole, INSTRUMENT, FOUR_FOUR, recipe("Random beats"), 0, 4 * K);
    FeelEditor::apply(later, INSTRUMENT, FOUR_FOUR, recipe("Random beats"), K, 3 * K);
    report.expect(whole.knots[0][K + 5] == later.knots[0][K + 5] && whole.knots[0][K + 5] == whole.knots[0][K + 40] &&
                      whole.knots[0][K + 5] != whole.knots[0][2 * K + 5],
                  "a beat drawn the same wherever the span starts, a level for each beat");

    FeelLanes written = bar();
    FeelEditor::apply(written, INSTRUMENT, FOUR_FOUR, recipe("Rise"), K, 2 * K);
    const FeelLanes cut = FeelPart::resized(written, 2.0);
    report.expect(cut.zones.size() == 1 && cut.zones[0].end() == 2 * K && FeelPart::fits(cut, INSTRUMENT.lanes()),
                  "lanes made shorter cut their zones");
    FeelLanes overlapping = written;
    overlapping.zones.push_back(overlapping.zones[0]);
    report.expect(FeelPart::fits(written, INSTRUMENT.lanes()) && !FeelPart::fits(overlapping, INSTRUMENT.lanes()),
                  "two zones on a knot of a lane do not fit");
}

void check_didgeridoo(test::TestReport& report)
{
    using namespace grms::didgeridoo;
    const DidgeridooFeel didgeridoo;
    const auto common = CommonShapes::all();
    report.expect(didgeridoo.shapes(DidgeridooLanes::lips).size() == common.size() &&
                      didgeridoo.shapes(DidgeridooLanes::vowel).size() == common.size() + 4 &&
                      didgeridoo.shapes(DidgeridooLanes::vowel)[0].name == common[0].name &&
                      didgeridoo.shape(DidgeridooLanes::vowel, "Di-ri") != nullptr &&
                      didgeridoo.shape(DidgeridooLanes::lips, "Di-ri") == nullptr,
                  "the common shapes on each lane, then the didgeridoo's own");

    DidgeridooPart part = DidgeridooLanes::blank("Groove", {}, 2);
    const auto write = [&](const LaneRecipe& r) {
        FeelEditor::apply(part.lanes, didgeridoo, part.signature, r, 0, 8 * K);
    };
    write(recipe("Di-ri", 0.0, 1.0, DidgeridooLanes::vowel));
    const auto& vowel = part.lanes.knots[DidgeridooLanes::vowel];
    report.expect(std::fabs(vowel[0] - GROOVE_TONGUE[3]) < 1e-12 && std::fabs(vowel[3] - GROOVE_TONGUE[0]) < 1e-12 &&
                      std::fabs(vowel[K / 4 + 3] - GROOVE_TONGUE[1]) < 1e-12 &&
                      std::fabs(vowel[K + K / 2 + 3] - GROOVE_TONGUE[2]) < 1e-12,
                  "the tongue's groove on the quarters of each beat, gliding from one to the next");
    write(recipe("Accents", 0.5, 0.75, DidgeridooLanes::breath));
    const auto& breath = part.lanes.knots[DidgeridooLanes::breath];
    report.expect(breath[K] == 1.5 && breath[K + K / 2] > 1.0 && breath[K + K / 2] < 1.05,
                  "the breath pushed on each beat, fading back to the player's own");
    // the accents in triplets and shuffled (Anthony, 17/12/2026), the tongue in triplets
    DidgeridooPart triplets = DidgeridooLanes::blank("Triplets", {}, 1);
    const auto knots_of = [&](const char* shape, std::size_t lane) {
        DidgeridooPart written = triplets;
        FeelEditor::apply(written.lanes, didgeridoo, written.signature, recipe(shape, 0.5, 0.75, lane), 0, 4 * K);
        return written.lanes.knots[lane];
    };
    const auto thirds = knots_of("Triplet accents", DidgeridooLanes::breath);
    const auto shuffled = knots_of("Shuffle accents", DidgeridooLanes::breath);
    const auto sixteenths = knots_of("Sixteenth accents", DidgeridooLanes::breath);
    report.expect(thirds[0] == 1.5 && thirds[K / 3] == 1.5 && thirds[2 * K / 3] == 1.5 && thirds[K / 3 - 1] < 1.5 &&
                      shuffled[0] == 1.5 && shuffled[2 * K / 3] == 1.5 && shuffled[K / 3] < 1.1 &&
                      sixteenths[K / 4] == 1.5 && sixteenths[3 * K / 4] == 1.5,
                  "the breath pushed on each third, on the first and last thirds, on each quarter");
    write(recipe("Di-ri triplets", 0.0, 1.0, DidgeridooLanes::vowel));
    const auto tongue = [&](std::size_t knot) { return part.lanes.knots[DidgeridooLanes::vowel][knot]; };
    report.expect(std::fabs(tongue(3) - GROOVE_TRIPLET_TONGUE[0]) < 1e-12 &&
                      std::fabs(tongue(K / 3 + 3) - GROOVE_TRIPLET_TONGUE[1]) < 1e-12 &&
                      std::fabs(tongue(2 * K / 3 + 3) - GROOVE_TRIPLET_TONGUE[2]) < 1e-12,
                  "the tongue's groove on the thirds of each beat");
    // a lane cleared on a stretch: its recipe cut on either side of it, the stretch at rest, the other lanes kept
    const auto breath_before = part.lanes.knots[DidgeridooLanes::breath];
    FeelEditor::clear(part.lanes, didgeridoo, DidgeridooLanes::vowel, K, 2 * K);
    std::size_t vowel_zones = 0;
    for (const FeelZone& zone : part.lanes.zones)
        vowel_zones += zone.recipe.lane == DidgeridooLanes::vowel ? 1u : 0u;
    const double rest = DidgeridooLanes::specs()[DidgeridooLanes::vowel].neutral;
    report.expect(vowel_zones == 2 && tongue(K) == rest && tongue(2 * K - 1) == rest &&
                      std::fabs(tongue(K / 3 + 3) - GROOVE_TRIPLET_TONGUE[1]) < 1e-12 &&
                      std::fabs(tongue(2 * K + 3) - GROOVE_TRIPLET_TONGUE[0]) < 1e-12 &&
                      part.lanes.knots[DidgeridooLanes::breath] == breath_before,
                  "a lane cleared on a stretch: back at rest there, its recipe on either side, the other lanes kept");
    write(recipe("Bar end", 0.0, 1.0, DidgeridooLanes::nose));
    const auto& nose = part.lanes.knots[DidgeridooLanes::nose];
    std::size_t breathing = 0;
    for (const double n : nose)
        breathing += n > 0.0 ? 1u : 0u;
    report.expect(nose[4 * K - 1] == 1.0 && nose[4 * K] == 0.0 && nose[3 * K] == 0.0 && breathing == 2 * 19,
                  "a breath through the nose before each bar, INHALE_BEATS long");
    const PartPerformance performance(part, {1000.0, 70.0, 1.6});
    report.expect(performance.at(4.0 - 0.1, 0.5).cheeks && !performance.at(3.0, 0.5).cheeks &&
                      performance.at(1.0, 0.5).pressure > performance.at(1.5, 0.5).pressure,
                  "played by its player: the cheeks before the bar, the accent on the beat");
}
} // namespace

int main()
{
    test::TestReport report("feel_recipes");
    check_dice(report);
    check_meter(report);
    check_recipe(report);
    check_editing(report);
    check_didgeridoo(report);
    return report.finish();
}
