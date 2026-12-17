// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// Run by the build: solves the didgeridoo player's lips and breath (instruments/didgeridoo/lip_calibration_solver.hpp)
// on the calibration bore, and writes them, every double exact, for instruments/didgeridoo/solved_lips.hpp. About two
// minutes: the network plays a few hundred drones.
#include "constants/air_columns.hpp"
#include "constants/didgeridoo/bore.hpp"
#include "instruments/didgeridoo/lip_calibration_solver.hpp"
#include "instruments/didgeridoo/tongue_modes.hpp"
#include "instruments/didgeridoo/vocal_tract_network.hpp"
#include "kit/header_tool.hpp"
#include "modules/resonators/bore_impedance.hpp"
#include "modules/resonators/bore_modes.hpp"

int main(int argc, char** argv)
{
    using namespace grms;
    using namespace grms::didgeridoo;
    return run_header_tool(argc, argv,
                           GeneratedHeader("solve_didgeridoo_lips",
                                           "the lips of instruments/didgeridoo/lip_calibration_solver.hpp",
                                           "grms::didgeridoo::solved"),
                           [](GeneratedHeader& header) {
                               const BoreImpedance bore({{CALIBRATION_BORE.begin(), CALIBRATION_BORE.end()},
                                                         air_columns::SMOOTH_WALL_LOSS});
                               const LipCalibration lips =
                                   LipCalibrationSolver::solve(BoreModes::of(bore, BAND_LOW, BAND_HIGH),
                                                               TongueModes(VocalTractNetwork::low_tongue(),
                                                                           VocalTractNetwork::high_tongue()),
                                                               CALIBRATION_RATE)
                                       .lips;
                               header.add("TUNING", lips.tuning, "natural frequency over the first free mode");
                               header.add("QUALITY", lips.quality, "w0 m / gamma");
                               header.add("REST_AREA", lips.rest_area, "m2, negative: pressed together");
                               header.add("GAIN", lips.gain, "m2/(Pa s2)");
                               header.add("LUNG_PRESSURE", lips.lung_pressure, "Pa");
                               header.add("RESONANCE", lips.resonance, "Hz, the calibration bore's first free mode");
                           });
}
