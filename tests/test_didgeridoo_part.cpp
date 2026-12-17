// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// A didgeridoo part on the Feel every instrument shares: its seven lanes; a blank part as long as its bars, holding
// the drone; and the player articulating what the lanes ask: a pause, the breath stopped before it and tongued in
// after it; a toot, the air stopped around its edges, the lips onto the bore's second resonance, the breath pushed
// in; a breath through the nose, the tongue sealing the mouth before it, the cheeks squeezing; a call, its folds
// closing as it begins and parting as it ends, its pitch over the drone, held within a man's voice. Nothing
// allocated while it plays. Played by the engine on the calibration bore, a part with a pause sounds the drone,
// falls silent, and sounds it again at its pitch.
#include <cmath>
#include <cstddef>
#include <vector>

#include "constants/didgeridoo/articulation.hpp"
#include "constants/didgeridoo/lanes.hpp"
#include "constants/didgeridoo/lips.hpp"
#include "constants/didgeridoo/player.hpp"
#include "constants/feel.hpp"
#include "instruments/didgeridoo/didgeridoo_engine.hpp"
#include "instruments/didgeridoo/didgeridoo_lanes.hpp"
#include "instruments/didgeridoo/didgeridoo_solver.hpp"
#include "instruments/didgeridoo/lip_motion_meter.hpp"
#include "instruments/didgeridoo/part_performance.hpp"
#include "instruments/didgeridoo/solved_lips.hpp"
#include "instruments/didgeridoo/tongue_modes.hpp"
#include "instruments/didgeridoo/vocal_tract_network.hpp"
#include "support/allocation_counter.hpp"
#include "support/test_report.hpp"

using namespace grms;
using namespace grms::didgeridoo;

namespace
{
using Lane = DidgeridooLanes::Lane;

constexpr double SECONDS_PER_BEAT = 0.5;  // 120 BPM
constexpr double SECOND = 1.0 / SECONDS_PER_BEAT; // beats
constexpr PlayerTuning TUNING{1000.0, 70.0, 1.6};
constexpr int K = feel::KNOTS_PER_BEAT;

// a part of one 4/4 bar, `lane` set to `value` on knots [from, to)
DidgeridooPart with(DidgeridooPart part, Lane lane, std::size_t from, std::size_t to, double value)
{
    for (std::size_t k = from; k < to; ++k)
        part.lanes.knots[lane][k] = value;
    return part;
}

DidgeridooPart bar() { return DidgeridooLanes::blank("Test", {}, 1); }

double seconds(std::size_t knot) { return static_cast<double>(knot) / K * SECONDS_PER_BEAT; }

Playing at(const PartPerformance& performance, double second)
{
    return performance.at(second * SECOND, SECONDS_PER_BEAT);
}

void check_lanes(test::TestReport& report)
{
    const auto specs = DidgeridooLanes::specs();
    report.expect(specs.size() == 7 && specs[Lane::breath].name == "Breath" && specs[Lane::nose].name == "Nose" &&
                      specs[Lane::breath].motion == feel::LaneMotion::gated &&
                      specs[Lane::voice].motion == feel::LaneMotion::gated &&
                      specs[Lane::toot].motion == feel::LaneMotion::held &&
                      specs[Lane::nose].motion == feel::LaneMotion::held &&
                      specs[Lane::vowel].motion == feel::LaneMotion::smooth,
                  "seven lanes: Breath and Voice fall silent, Toot and Nose are held, the others smooth");
    const DidgeridooPart waltz = DidgeridooLanes::blank("Waltz", {6, 8}, 2);
    report.expect(waltz.lanes.knots[Lane::pitch].size() == static_cast<std::size_t>(6 * K) &&
                      DidgeridooLanes::fits(waltz),
                  "a blank part as long as its bars (two of 6/8: six quarter notes)");
    report.expect(!DidgeridooLanes::fits(with(bar(), Lane::lips, 0, 1, 2.0)) &&
                      !DidgeridooLanes::fits({"Short", {}, 2, bar().lanes}),
                  "a part whose lanes leave their values, or are not as long as its bars, does not fit");

    const PartPerformance blank(bar(), TUNING);
    const Playing p = at(blank, 0.7);
    report.expect(p.pressure == TUNING.lungs && p.tension == 1.0 && p.tongue == VOWEL_NEUTRAL && p.voice == 0.0 &&
                      !p.cheeks,
                  "a blank part holds the drone, the player's own breath, the tongue halfway, silent");
}

void check_pause(test::TestReport& report)
{
    const std::size_t from = K, to = 2 * K; // the second beat silent
    const PartPerformance pause(with(bar(), Lane::breath, from, to, 0.0), TUNING);
    report.expect(at(pause, seconds(from) - CLOSING / 2).pressure < TUNING.lungs &&
                      at(pause, seconds(from) - CLOSING / 2).pressure > 0.0 &&
                      at(pause, seconds(from) - 2 * CLOSING).pressure == TUNING.lungs,
                  "the breath stopped by the tongue over CLOSING before the pause");
    report.expect(at(pause, seconds(from) + 0.1).pressure == 0.0 && at(pause, seconds(to) - 1e-4).pressure == 0.0,
                  "silent through it");
    report.expect(std::fabs(at(pause, seconds(to) + TONGUED / 2).pressure - TUNING.lungs / 2) < 1e-6 &&
                      std::fabs(at(pause, seconds(to) + TONGUED).pressure - TUNING.lungs) < 1e-6,
                  "tongued in after it, at once (TONGUED)");
}

void check_toot(test::TestReport& report)
{
    const std::size_t from = 2 * K, to = 2 * K + K / 2;
    const PartPerformance toot(with(bar(), Lane::toot, from, to, 1.0), TUNING);
    const Playing in = at(toot, seconds(from) + 0.1);
    report.expect(in.tension == TUNING.toot_tension && std::fabs(in.pressure - TUNING.lungs * (1.0 + TOOT_PUSH)) < 1e-9,
                  "a toot: the lips onto the second resonance, the breath pushed in");
    report.expect(at(toot, seconds(from) - STOP + CLOSING + 1e-4).pressure == 0.0 &&
                      at(toot, seconds(from) - 1e-4).pressure == 0.0 &&
                      at(toot, seconds(from) - STOP - 1e-4).pressure == TUNING.lungs,
                  "the air stopped STOP before it starts");
    report.expect(at(toot, seconds(to) - 1e-4).pressure == 0.0 &&
                      std::fabs(at(toot, seconds(to) + TONGUED).pressure - TUNING.lungs) < 1e-6,
                  "and before it ends, let through again after each edge");
    const PartPerformance lipped(with(bar(), Lane::lips, 0, static_cast<std::size_t>(4 * K), -1.0), TUNING);
    report.expect(std::fabs(at(lipped, 0.3).tension - (1.0 - LIPS_BEND)) < 1e-12, "lipped down");
}

void check_nose(test::TestReport& report)
{
    const std::size_t from = K, to = K + 20; // 0.2 s at 120 BPM: an inhalation [T06]
    const PartPerformance nose(with(bar(), Lane::nose, from, to, 1.0), TUNING);
    const Playing in = at(nose, seconds(from) + 0.05);
    report.expect(in.cheeks && in.tongue == 0.0 &&
                      std::fabs(in.pressure - TUNING.lungs * (1.0 + CHEEK_PUSH)) < 1e-9,
                  "breathing in: the cheeks squeeze, the tongue seals the mouth");
    const Playing before = at(nose, seconds(from) - GLIDE / 2);
    report.expect(!before.cheeks && std::fabs(before.tongue - VOWEL_NEUTRAL / 2) < 1e-9,
                  "the tongue gliding to seal it GLIDE before");
    report.expect(at(nose, seconds(to) + GLIDE).tongue == VOWEL_NEUTRAL, "and let go GLIDE after");
}

void check_voice(test::TestReport& report)
{
    const std::size_t from = K, to = 3 * K;
    const PartPerformance call(with(bar(), Lane::voice, from, to, 0.8), TUNING);
    const Playing sung = at(call, seconds(from) + 0.2);
    report.expect(std::fabs(sung.voice - TUNING.drone * std::exp2(PITCH_NEUTRAL / 12.0)) < 1e-9 &&
                      std::fabs(sung.voice_depth - 0.8) < 1e-12,
                  "a call sung a fifth over the drone, its folds as closed as the lane says");
    report.expect(std::fabs(at(call, seconds(from) + VOICE_ONSET / 2).voice_depth - 0.4) < 1e-9 &&
                      std::fabs(at(call, seconds(to) - VOICE_ONSET / 4).voice_depth - 0.2) < 1e-9,
                  "closing as it begins, parting as it ends (VOICE_ONSET)");
    report.expect(at(call, seconds(to) + 0.1).voice == 0.0, "silent after it");
    const PartPerformance high(with(with(bar(), Lane::voice, 0, 4 * K, 1.0), Lane::pitch, 0, 4 * K, PITCH_HIGHEST),
                               TUNING);
    report.expect(at(high, 0.5).voice == MALE_PHONATION.high, "held within a man's voice [HDP71]");
}

void check_no_allocation(test::TestReport& report)
{
    const PartPerformance performance(with(with(bar(), Lane::breath, K, 2 * K, 0.0), Lane::toot, 3 * K, 3 * K + 8, 1.0),
                                      TUNING);
    const long before = test::AllocationCounter::counted();
    double sum = 0.0;
    {
        const test::AllocationCounter counter;
        for (int i = 0; i < 48000; ++i)
            sum += performance.at(i / 24000.0, SECONDS_PER_BEAT).pressure;
    }
    report.expect(test::AllocationCounter::counted() == before && sum > 0.0, "played without allocating");
}

// the drone's frequency over `seconds` of the engine's lips, from `start`
double drone(DidgeridooEngine& engine, const PartPerformance& performance, double& clock, double length,
             double sample_rate)
{
    std::vector<double> opening, flow, mouth;
    float a = 0.0f, b = 0.0f;
    float* points[] = {&a, &b};
    const auto count = static_cast<int>(length * sample_rate);
    for (int i = 0; i < count; ++i, clock += 1.0 / sample_rate)
    {
        engine.play(performance.at(clock * SECOND, SECONDS_PER_BEAT));
        engine.render_points(points, 1);
        opening.push_back(engine.loop().opening());
        flow.push_back(engine.loop().flow());
        mouth.push_back(engine.loop().mouth_pressure());
    }
    return LipMotionMeter::of(opening, flow, mouth, sample_rate).frequency;
}

void check_played(test::TestReport& report)
{
    constexpr double RATE = 48000.0;
    DidgeridooSolver solver;
    const DidgeridooModel model = solver.solve({}, nullptr);
    DidgeridooEngine engine(std::make_shared<const TongueModes>(VocalTractNetwork::low_tongue(),
                                                                VocalTractNetwork::high_tongue()),
                            SOLVED_LIPS, RATE);
    engine.set_model(&model);
    // two bars at 120 BPM: the drone 1.5 s, silent 0.5 s, the drone again
    DidgeridooPart part = DidgeridooLanes::blank("Pause", {}, 2);
    part = with(std::move(part), Lane::breath, 3 * K, 4 * K, 0.0);
    const PartPerformance performance(part, PartPerformance::tuning(model, SOLVED_LIPS));
    double clock = 0.0;
    drone(engine, performance, clock, 1.0, RATE);
    const double first = drone(engine, performance, clock, 0.5, RATE);
    drone(engine, performance, clock, 0.4, RATE);
    const double pressed = engine.loop().opening(), mouth = engine.loop().mouth_pressure();
    drone(engine, performance, clock, 1.1, RATE);
    const double again = drone(engine, performance, clock, 0.5, RATE);
    const double f1 = DidgeridooLoop::first_mode(model.bore);
    report.expect(first > f1 && first < f1 * (1.0 + PLAYING_RANGE), "the drone before the pause, above f1");
    report.expect(pressed <= 0.0 && std::fabs(mouth) < 50.0, "the lips closed in the pause, the mouth at rest");
    report.expect(std::fabs(again / first - 1.0) < 0.005, "the drone again after it, at its pitch");
}
} // namespace

int main()
{
    test::TestReport report("didgeridoo_part");
    check_lanes(report);
    check_pause(report);
    check_toot(report);
    check_nose(report);
    check_voice(report);
    check_no_allocation(report);
    check_played(report);
    return report.finish();
}
