// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// A bore eaten by termites: its walls as rough as calibrated (the calibration bore's Q1 at the middle of the 38
// instruments of [S07], where [F06]'s rough value sharpens it less than any of them); its galleries drawn within their
// depth, the ends kept, one tree one bore; every tree's bore within all of [S07]'s ranges, each tree its own; a PVC
// pipe eaten no further from them than smooth; and on it the calibrated player holds a drone on the first mode.
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <numbers>
#include <set>
#include <string>

#include "constants/air_columns.hpp"
#include "constants/didgeridoo/bore.hpp"
#include "constants/didgeridoo/lips.hpp"
#include "instruments/didgeridoo/bore_designer.hpp"
#include "instruments/didgeridoo/bore_signature_meter.hpp"
#include "instruments/didgeridoo/drone_probe.hpp"
#include "instruments/didgeridoo/lip_calibration_solver.hpp"
#include "instruments/didgeridoo/solved_lips.hpp"
#include "instruments/didgeridoo/termite_bore.hpp"
#include "instruments/didgeridoo/tongue_modes.hpp"
#include "instruments/didgeridoo/vocal_tract_network.hpp"
#include "modules/resonators/bore_modes.hpp"
#include "support/test_report.hpp"

using namespace grms;
using namespace grms::didgeridoo;

namespace
{
constexpr double CALIBRATED_TOLERANCE = 0.05; // of Q1, the constant rounded
constexpr std::uint64_t TREES = 4;
constexpr std::uint64_t PLAYED_TREES = 2;
constexpr double SAMPLE_RATE = 48000.0;
constexpr double OPEN_TOLERANCE = 0.1; // of the cycle, as on the calibration bore (test_didgeridoo_loop)

void print(const char* name, const BoreSignature& s)
{
    std::printf("  %s: f1 %.1f Hz, Z1 %.1f MPa s/m3, Z0 %.2f, Q1 %.1f, f2/f1 %.2f, lambda %.2f per kHz, harmonicity "
                "%.2f, max 1-2 kHz %.2f\n",
                name, s.first_resonance, s.first_peak * 1e-6, s.characteristic * 1e-6, s.first_quality,
                s.second_to_first, s.peak_decay * 1e3, s.harmonicity, s.high_impedance * 1e-6);
}

void check_walls(test::TestReport& report)
{
    const BoreSignature termite = BoreSignatureMeter::of(BoreImpedance(BoreDesigner::profile({}, TERMITE_WALL_LOSS)));
    const BoreSignature rough = BoreSignatureMeter::of(BoreImpedance(BoreDesigner::profile({}, ROUGH_WALL_LOSS)));
    print("calibration bore, termite walls", termite);
    print("calibration bore, [F06]'s rough walls", rough);
    const double middle = std::sqrt(FIRST_QUALITY_FACTORS.low * FIRST_QUALITY_FACTORS.high);
    report.expect(std::fabs(termite.first_quality / middle - 1.0) < CALIBRATED_TOLERANCE,
                  "termite walls put the calibration bore's Q1 at the middle of the 38 [S07]");
    report.expect(BoreSignatureMeter::measured(termite), "all of it within the 38 instruments [S07]");
    report.expect(rough.first_quality < FIRST_QUALITY_FACTORS.low &&
                      rough.first_peak / rough.characteristic < FIRST_PEAK_RATIOS.low,
                  "[F06]'s rough value over a whole bore sharpens it less than any of the 38");
}

void check_galleries(test::TestReport& report)
{
    const BoreDesign design;
    WhiteNoise noise(7), same(7), other(8);
    const BoreProfile eaten = TermiteBore::drawn(design, noise);
    bool within = true;
    double x = 0.0;
    for (std::size_t i = 1; i < eaten.segments.size(); ++i)
    {
        x += eaten.segments[i - 1].length;
        const double drawn = eaten.segments[i].entry_diameter, smooth = BoreDesigner::diameter_at(design, x);
        within = within && std::fabs(drawn / smooth - 1.0) <= GALLERY_DEPTH && drawn == eaten.segments[i - 1].exit_diameter;
    }
    report.expect(within, "each gallery within its depth of the design, the cones joined");
    report.expect(eaten.segments.front().entry_diameter == design.mouth_diameter &&
                      eaten.segments.back().exit_diameter == design.end_diameter,
                  "the mouth and the open end kept");
    report.expect(std::fabs(static_cast<double>(eaten.segments.size()) * eaten.segments[0].length - design.length) <
                          1e-12 &&
                      eaten.wall_loss == TERMITE_WALL_LOSS,
                  "the design's length, termite walls");
    report.expect(TermiteBore::drawn(design, same) == eaten, "the same tree draws the same bore");
    report.expect(!(TermiteBore::drawn(design, other) == eaten), "another tree another bore");
}

void check_trees(test::TestReport& report)
{
    std::set<double> heights;
    bool measured = true;
    for (std::uint64_t tree = 1; tree <= TREES; ++tree)
    {
        const BoreSignature s = BoreSignatureMeter::of(BoreImpedance(TermiteBore::of({}, tree)));
        print(("tree " + std::to_string(tree)).c_str(), s);
        measured = measured && BoreSignatureMeter::measured(s);
        heights.insert(s.high_impedance);
    }
    report.expect(measured, "every tree's bore within all the ranges of the 38 instruments [S07]");
    report.expect(heights.size() == TREES, "each tree its own impedance");
    const BoreDesign pipe{1.2, 0.038, 0.038, 1.0};
    const auto smooth = BoreSignatureMeter::held(
        BoreSignatureMeter::of(BoreImpedance(BoreDesigner::profile(pipe, TERMITE_WALL_LOSS))));
    const auto eaten = BoreSignatureMeter::held(BoreSignatureMeter::of(BoreImpedance(TermiteBore::of(pipe, 1))));
    report.expect((smooth & ~eaten).none(), "a pipe eaten no further from the 38 than smooth");
}

void check_drones(test::TestReport& report)
{
    const TongueModes tongues(VocalTractNetwork::low_tongue(), VocalTractNetwork::high_tongue());
    for (std::uint64_t tree = 1; tree <= PLAYED_TREES; ++tree)
    {
        const BoreResponse response = BoreModes::of(BoreImpedance(TermiteBore::of({}, tree)), BAND_LOW, BAND_HIGH);
        const double first = DidgeridooLoop::first_mode(response);
        const double second = response.input.poles[1].imag() / (2.0 * std::numbers::pi);
        for (const double tongue : {1.0, 0.0})
        {
            const LipMotion m = DroneProbe::of(response, tongues, SOLVED_LIPS, tongue, SAMPLE_RATE);
            const std::string where = " (tree " + std::to_string(tree) + (tongue > 0.5 ? ", tongue high)" : ", tongue low)");
            std::printf("  %s: f1 %.1f Hz, drone %.3f f1, open %.3f, peak %.1f mm2\n", where.c_str(), first,
                        m.frequency / first, m.open_fraction, m.peak_area * 1e6);
            report.expect(m.frequency > 0.0 && std::fabs(std::log(m.frequency / first)) <
                                                   std::fabs(std::log(m.frequency / second)),
                          "a drone on the first mode" + where);
            report.expect(std::fabs(m.open_fraction - OPEN_FRACTION) < OPEN_TOLERANCE,
                          "the lips open about half the cycle" + where);
        }
    }
}
} // namespace

int main()
{
    test::TestReport report("termite_bore");
    check_walls(report);
    check_galleries(report);
    check_trees(report);
    check_drones(report);
    return report.finish();
}
