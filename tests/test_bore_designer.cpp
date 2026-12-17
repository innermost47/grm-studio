// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// The bore a composer chooses: its column (the default is the calibration bore; a PVC pipe one cylinder, a cone one
// cone), held within what was measured (diameters, then the length that keeps the first resonance a measured one,
// found where that resonance is 105 and 50 Hz); and on the bores a composer may choose, from a narrow PVC pipe to the
// widest flare measured, at their shortest and longest, the calibrated player tunes the lips to the bore and holds a
// drone on its first mode, the lips closed about half of each cycle, wherever the bore's second resonance lies over
// its first as on the 38 instruments of [S07] (2.6 to 3). A cone flaring from the mouth spaces them closer (about
// 2.1): it may leap to its second mode, tongue high, as nothing measured says a player holds it.
#include <cmath>
#include <cstdio>
#include <numbers>
#include <string>

#include "constants/didgeridoo/bore.hpp"
#include "constants/didgeridoo/lips.hpp"
#include "instruments/didgeridoo/bore_designer.hpp"
#include "instruments/didgeridoo/drone_probe.hpp"
#include "instruments/didgeridoo/lip_calibration_solver.hpp"
#include "instruments/didgeridoo/solved_lips.hpp"
#include "instruments/didgeridoo/tongue_modes.hpp"
#include "instruments/didgeridoo/vocal_tract_network.hpp"
#include "modules/resonators/bore_impedance.hpp"
#include "modules/resonators/bore_modes.hpp"
#include "support/test_report.hpp"

using namespace grms;
using namespace grms::didgeridoo;

namespace
{
constexpr double SAMPLE_RATE = 48000.0;
constexpr double RESONANCE_TOLERANCE = 0.05; // Hz, where a held length puts the first resonance
constexpr double OPEN_TOLERANCE = 0.1;       // of the cycle, as on the calibration bore (test_didgeridoo_loop)

void check_profiles(test::TestReport& report)
{
    const BoreProfile calibration = BoreDesigner::profile({});
    report.expect(calibration.segments.size() == CALIBRATION_BORE.size() &&
                      std::equal(CALIBRATION_BORE.begin(), CALIBRATION_BORE.end(), calibration.segments.begin(),
                                 [](const BoreSegment& a, const BoreSegment& b) {
                                     return std::fabs(a.length - b.length) < 1e-12 &&
                                            a.entry_diameter == b.entry_diameter && a.exit_diameter == b.exit_diameter;
                                 }),
                  "the default design is the calibration bore");
    const BoreProfile pipe = BoreDesigner::profile({1.2, 0.038, 0.038, 1.0});
    report.expect(pipe.segments.size() == 1 && pipe.segments[0] == BoreSegment{1.2, 0.038, 0.038},
                  "a design that never flares is one cylinder");
    const BoreProfile cone = BoreDesigner::profile({1.3, 0.030, 0.120, 0.0}, ROUGH_WALL_LOSS);
    report.expect(cone.segments.size() == 1 && cone.segments[0] == BoreSegment{1.3, 0.030, 0.120} &&
                      cone.wall_loss == ROUGH_WALL_LOSS,
                  "a design that flares from the mouth is one cone, its walls as given");
}

void check_held(test::TestReport& report)
{
    const BoreDesign wild{9.0, 0.010, 0.400, 2.0};
    const BoreDesign held = BoreDesigner::held(wild);
    report.expect(held.mouth_diameter == PVC_DIAMETERS.low &&
                      held.end_diameter == FLARE_RATIOS.high * PVC_DIAMETERS.low && held.flare_start == 1.0,
                  "diameters and flare held within what was measured, flaring no more than [S07]'s did");
    report.expect(BoreDesigner::held({1.3, 0.045, 0.400, 0.5}).end_diameter == FAR_END_DIAMETERS.high,
                  "no open end wider than measured [T06]");
    const BoreDesign sealed = BoreDesigner::held({1.3, 0.070, 0.030, 0.5});
    report.expect(sealed.mouth_diameter == WIDEST_SEALED_MOUTH && sealed.end_diameter == WIDEST_SEALED_MOUTH,
                  "no wider mouth than a face seals [SP08], no open end narrower than the mouth");
    const MeasuredRange lengths = BoreDesigner::lengths(held);
    std::printf("  a 25 mm pipe: %.3f to %.3f m\n", lengths.low, lengths.high);
    report.expect(std::fabs(BoreDesigner::first_resonance({lengths.low, held.mouth_diameter, held.end_diameter, 1.0}) -
                            FIRST_RESONANCES.high) < RESONANCE_TOLERANCE &&
                      std::fabs(BoreDesigner::first_resonance({lengths.high, held.mouth_diameter, held.end_diameter, 1.0}) -
                                FIRST_RESONANCES.low) < RESONANCE_TOLERANCE,
                  "the shortest and longest lengths sound 105 and 50 Hz [S07]");
    report.expect(held.length == lengths.high, "a bore too long held at its longest");
    const BoreDesign calibration = BoreDesigner::held({});
    report.expect(calibration == BoreDesign{}, "a measured design left as it is");
    report.expect(BoreDesigner::first_resonance({1.6, 0.04, 0.09, 0.5}) <
                      BoreDesigner::first_resonance({1.4, 0.04, 0.09, 0.5}),
                  "a longer bore sounds lower");
}

void check_drones(test::TestReport& report)
{
    const TongueModes tongues(VocalTractNetwork::low_tongue(), VocalTractNetwork::high_tongue());
    struct Named
    {
        const char* name;
        BoreDesign design;
    };
    const Named designs[] = {
        {"narrow PVC pipe", {1.2, 0.025, 0.025, 1.0}},
        {"wide PVC pipe", {1.2, 0.050, 0.050, 1.0}},
        {"calibration bore", {}},
        {"narrow bore, flaring from its middle", {1.4, 0.030, 0.060, 0.5}},
        {"wide bore, a bell at its end", {1.4, 0.050, 0.150, 0.8}},
        {"long conical horn [SP08]", {1.2, 0.026, 0.080, 1.0 / 3.0}},
        {"widest cone measured", {1.4, 0.030, 0.117, 0.0}},
    };
    for (const Named& named : designs)
    {
        const MeasuredRange lengths = BoreDesigner::lengths(named.design);
        for (const double length : {lengths.low, lengths.high})
        {
            BoreDesign design = named.design;
            design.length = length;
            const BoreResponse response = BoreModes::of(BoreImpedance(BoreDesigner::profile(design)), BAND_LOW,
                                                        BAND_HIGH);
            const double first = DidgeridooLoop::first_mode(response);
            const double second = response.input.poles[1].imag() / (2.0 * std::numbers::pi);
            const bool measured_like = SECOND_TO_FIRST.holds(std::round(second / first * 100.0) / 100.0);
            const std::string where = std::string(" (") + named.name + ", " + std::to_string(length).substr(0, 5) +
                                      " m)";
            for (const double tongue : {1.0, 0.0})
            {
                const LipMotion m = DroneProbe::of(response, tongues, SOLVED_LIPS, tongue, SAMPLE_RATE);
                std::printf("  %s tongue %.0f: f1 %.1f Hz, f2 %.2f f1, drone %.3f f1, open %.3f, peak %.1f mm2, "
                            "flow %.3f L/s, mouth %.0f Pa\n",
                            where.c_str(), tongue, first, second / first, m.frequency / first, m.open_fraction,
                            m.peak_area * 1e6, m.mean_flow * 1e3, m.mouth_pressure);
                if (!measured_like)
                    continue;
                // on the first mode: nearer it than the second, in pitch
                report.expect(m.frequency > 0.0 && std::fabs(std::log(m.frequency / first)) <
                                                       std::fabs(std::log(m.frequency / second)),
                              "a drone on the first mode" + where);
                report.expect(std::fabs(m.open_fraction - OPEN_FRACTION) < OPEN_TOLERANCE,
                              "the lips open about half the cycle" + where);
            }
        }
    }
}
} // namespace

int main()
{
    test::TestReport report("bore_designer");
    check_profiles(report);
    check_held(report);
    check_drones(report);
    return report.finish();
}
