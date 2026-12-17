// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// The didgeridoo on the audio thread: its two points (the open end the bore's length from the lips, the nose above
// them); its bore down from the lips to the floor, never steeper than 60 degrees, leaning on its support else; the
// engine is the loop and the nose played by hand, bit for bit, whatever its blocks; silent without a bore; a new bore
// set while it plays allocates nothing and is played at its own pitch; the solver gives the bore asked for (held,
// smooth or eaten), again without solving, and has room for the longest bore a composer may choose; what a block costs.
#include <cmath>
#include <cstdio>
#include <memory>
#include <numbers>
#include <string>
#include <vector>

#include "constants/didgeridoo/bore.hpp"
#include "constants/didgeridoo/lips.hpp"
#include "constants/didgeridoo/player.hpp"
#include "instruments/didgeridoo/didgeridoo_engine.hpp"
#include "instruments/didgeridoo/didgeridoo_layout.hpp"
#include "instruments/didgeridoo/didgeridoo_solver.hpp"
#include "instruments/didgeridoo/lip_motion_meter.hpp"
#include "instruments/didgeridoo/solved_lips.hpp"
#include "instruments/didgeridoo/tongue_modes.hpp"
#include "instruments/didgeridoo/vocal_tract_network.hpp"
#include "kit/cost_meter.hpp"
#include "support/allocation_counter.hpp"
#include "support/test_report.hpp"

using namespace grms;
using namespace grms::didgeridoo;

namespace
{
constexpr double SAMPLE_RATE = 48000.0;
constexpr int CONTROL = 64;          // samples between two changes of what the player does
constexpr int PLAYED = 48000;        // samples compared, a second
constexpr double PITCH_TOLERANCE = 0.06; // of f1, a player's range [F06]
constexpr int COST_BLOCK = 256;

const std::shared_ptr<const TongueModes> TONGUES =
    std::make_shared<const TongueModes>(VocalTractNetwork::low_tongue(), VocalTractNetwork::high_tongue());

// a little of everything the player does, changed every CONTROL samples
Playing playing_at(int sample)
{
    Playing p;
    const double t = sample / SAMPLE_RATE;
    p.pressure = SOLVED_LIPS.lung_pressure * std::min(1.0, t / 0.05);
    p.tongue = 0.5 + 0.4 * std::sin(2.0 * std::numbers::pi * 3.0 * t);
    p.voice = t > 0.5 ? 106.0 : 0.0;
    p.cheeks = t > 0.8;
    return p;
}

void check_layout(test::TestReport& report)
{
    const auto points = DidgeridooLayout::points(1.5);
    report.expect(points[DidgeridooLayout::OPEN_END] == Pose{{1.5, 0.0, 0.0}} &&
                      points[DidgeridooLayout::NOSE] == Pose{{0.0, 0.0, NOSE_ABOVE_LIPS}},
                  "the open end the bore's length from the lips, the nose above them");
    // lips 1.1 m above the floor: a 1.5 m bore reaches it; 1.2 m too steeply, and leans on its support
    const double reaching = DidgeridooLayout::slope(1.5, 1.1);
    report.expect(std::fabs(1.5 * std::sin(reaching * std::numbers::pi / 180.0) - 1.1) < 1e-12 &&
                      !DidgeridooLayout::supported(1.5, 1.1),
                  "a bore long enough: its open end on the floor");
    report.expect(DidgeridooLayout::slope(1.2, 1.1) == MOST_SLOPE && DidgeridooLayout::supported(1.2, 1.1),
                  "a bore too short: at its steepest, on its support");
}

void check_engine(test::TestReport& report, const DidgeridooModel& model)
{
    // by hand: the loop and the nose
    DidgeridooLoop loop(model.bore, *TONGUES, SOLVED_LIPS, SAMPLE_RATE);
    NoseBreath nose(SAMPLE_RATE);
    const double radiated =
        AirDensity::of(AirConditions{}) / (4.0 * std::numbers::pi * scene::SOURCE_REFERENCE_DISTANCE);
    std::vector<float> open_end(PLAYED), nostrils(PLAYED);
    bool breathing_in = false;
    for (int i = 0; i < PLAYED; ++i)
    {
        if (i % CONTROL == 0)
        {
            const Playing p = playing_at(i);
            loop.play(p);
            breathing_in = p.cheeks;
        }
        open_end[static_cast<std::size_t>(i)] = static_cast<float>(radiated * loop.step());
        nostrils[static_cast<std::size_t>(i)] = static_cast<float>(radiated * nose.step(loop.flow(), breathing_in));
    }
    for (const int block : {1, 16, CONTROL})
    {
        DidgeridooEngine engine(TONGUES, SOLVED_LIPS, SAMPLE_RATE);
        engine.set_model(&model);
        std::vector<float> a(PLAYED), b(PLAYED);
        for (int i = 0; i < PLAYED; i += block)
        {
            if (i % CONTROL == 0)
                engine.play(playing_at(i));
            float* points[] = {a.data() + i, b.data() + i};
            engine.render_points(points, block);
        }
        report.expect(a == open_end && b == nostrils,
                      "the engine is the loop and the nose, bit for bit, in blocks of " + std::to_string(block));
    }
    DidgeridooEngine idle(TONGUES, SOLVED_LIPS, SAMPLE_RATE);
    idle.play(playing_at(PLAYED / 2));
    std::vector<float> a(CONTROL, 1.0f), b(CONTROL, 1.0f);
    float* points[] = {a.data(), b.data()};
    idle.render_points(points, CONTROL);
    report.expect(a == std::vector<float>(CONTROL, 0.0f) && b == a, "silent without a bore");
}

// the drone's frequency over half a second, after a second of it
double drone_after(DidgeridooEngine& engine)
{
    Playing p;
    p.pressure = SOLVED_LIPS.lung_pressure;
    engine.play(p);
    float a = 0.0f, b = 0.0f;
    float* points[] = {&a, &b};
    const int settle = static_cast<int>(SAMPLE_RATE), measure = static_cast<int>(SAMPLE_RATE / 2);
    std::vector<double> opening, flow, mouth;
    opening.reserve(static_cast<std::size_t>(measure));
    flow.reserve(static_cast<std::size_t>(measure));
    mouth.reserve(static_cast<std::size_t>(measure));
    for (int i = 0; i < settle + measure; ++i)
    {
        engine.render_points(points, 1);
        if (i >= settle)
        {
            opening.push_back(engine.loop().opening());
            flow.push_back(engine.loop().flow());
            mouth.push_back(engine.loop().mouth_pressure());
        }
    }
    return LipMotionMeter::of(opening, flow, mouth, SAMPLE_RATE).frequency;
}

void check_swap(test::TestReport& report, const DidgeridooModel& first, const DidgeridooModel& second)
{
    DidgeridooEngine engine(TONGUES, SOLVED_LIPS, SAMPLE_RATE);
    engine.set_model(&first);
    const double before = drone_after(engine);
    std::vector<float> a(CONTROL), b(CONTROL);
    float* points[] = {a.data(), b.data()};
    const long before_swap = test::AllocationCounter::counted();
    {
        const test::AllocationCounter counter;
        engine.set_model(&second);
        for (int i = 0; i < PLAYED; i += CONTROL)
        {
            engine.play(playing_at(i));
            engine.render_points(points, CONTROL);
        }
    }
    const double after = drone_after(engine);
    const double f1 = first.bore.input.poles.front().imag() / (2.0 * std::numbers::pi);
    const double f2 = second.bore.input.poles.front().imag() / (2.0 * std::numbers::pi);
    std::printf("  drone %.1f Hz on a first mode of %.1f Hz, then %.1f Hz on %.1f Hz\n", before, f1, after, f2);
    report.expect(test::AllocationCounter::counted() == before_swap, "a new bore set and played allocates nothing");
    report.expect(std::fabs(before / f1 - 1.0) < PITCH_TOLERANCE && std::fabs(after / f2 - 1.0) < PITCH_TOLERANCE,
                  "each bore played at its own pitch");
}

void check_solver(test::TestReport& report)
{
    DidgeridooSolver solver;
    const BoreRequest wild{{9.0, 0.040, 0.090, 2.0 / 3.0}};
    const DidgeridooModel held = solver.solve(wild, nullptr);
    report.expect(std::fabs(held.length - BoreDesigner::lengths(wild.design).high) < 1e-9,
                  "the bore asked for held within what was measured");
    const Solved<BoreRequest, DidgeridooModel> last{wild, held};
    const DidgeridooModel again = solver.solve(wild, &last);
    report.expect(again.bore.input.poles == held.bore.input.poles, "the same request not solved again");
    const BoreRequest eaten{{}, BoreWall::termite, 1};
    report.expect(DidgeridooSolver::profile(eaten) == TermiteBore::of({}, 1), "a termite bore eaten by its tree");
    std::size_t most = 0;
    // the longest: cones flaring from the narrowest mouths as far as measured (pole counts of every shape: 16c)
    for (const BoreDesign design : {BoreDesign{9.0, 0.025, 0.200, 0.0}, BoreDesign{9.0, 0.030, 0.117, 0.0}})
        most = std::max(most, solver.solve({design}, nullptr).bore.input.poles.size());
    std::printf("  the longest bores: %zu free modes at most, room for %zu\n", most, MAX_BORE_MODES);
    report.expect(most <= MAX_BORE_MODES, "room for the longest bore a composer may choose");
}
} // namespace

int main()
{
    test::TestReport report("didgeridoo_engine");
    check_layout(report);
    DidgeridooSolver solver;
    const DidgeridooModel calibration = solver.solve({}, nullptr);
    const DidgeridooModel bass = solver.solve({{2.0, 0.045, 0.110, 0.7}, BoreWall::termite, 2}, nullptr);
    check_engine(report, calibration);
    check_swap(report, calibration, bass);
    check_solver(report);
    // what a block costs on this machine, against its length in time (not a check: machines differ)
    DidgeridooEngine engine(TONGUES, SOLVED_LIPS, SAMPLE_RATE);
    engine.set_model(&bass);
    std::vector<float> a(COST_BLOCK), b(COST_BLOCK);
    float* points[] = {a.data(), b.data()};
    int sample = 0;
    const CostStats cost = CostMeter::measure(
        [&] {
            engine.play(playing_at(sample % PLAYED));
            engine.render_points(points, COST_BLOCK);
            sample += COST_BLOCK;
        },
        100, 400, 0.5);
    const double block = COST_BLOCK / SAMPLE_RATE;
    std::printf("  a block of %d samples: median %.1f us, p99 %.1f us, %.1f %% of its time\n", COST_BLOCK,
                cost.median * 1e6, cost.p99 * 1e6, 100.0 * cost.median / block);
    report.expect(cost.median < block, "faster than real time");
    return report.finish();
}
