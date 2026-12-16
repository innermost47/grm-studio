// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// Run by the build: solves the hand pan's calibrations (instruments/handpan/calibration_solver.hpp) and the scale of
// its fields' outlines (instruments/handpan/outline_scale.hpp), and writes them, every double exact, for
// instruments/handpan/handpan_instrument.hpp and instruments/handpan/shell_layout.hpp.
#include "instruments/handpan/calibration_solver.hpp"
#include "instruments/handpan/outline_scale.hpp"
#include "kit/header_tool.hpp"

int main(int argc, char** argv)
{
    using namespace grms;
    return run_header_tool(argc, argv,
                           GeneratedHeader("solve_handpan_calibration",
                                           "the calibrations of instruments/handpan/calibration_solver.hpp",
                                           "grms::handpan::solved"),
                           [](GeneratedHeader& header) {
                               const handpan::Calibration c = handpan::solve_calibration();
                               header.add("OCTAVE", c.participation.octave, "participation, value and spread");
                               header.add("FIFTH", c.participation.fifth, "participation, value and spread");
                               header.add("UNTUNED", c.participation.untuned, "participation, value and spread");
                               header.add("CLICK", c.participation.click, "participation, value and spread");
                               header.add("COUPLING_RATE", c.coupling_rate, "g, 1/s");
                               header.add("MISTUNING_SPREAD", c.mistuning_spread, "relative, rms");
                               header.add("OUTLINE_SCALE", handpan::OutlineScale::solve(),
                                          "a field's axes over its plate's diameter, value and spread");
                           });
}
