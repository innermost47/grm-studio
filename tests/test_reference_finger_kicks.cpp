// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// The velocity a finger strike gives each mode is GRM Hand Pan v0.2.3's, bit for bit: every mode of every field of a
// complete reference model, at every MIDI velocity, with the weights its calibration gives the modes.
#include <cstddef>

#include "modules/exciters/finger/finger_kicks.hpp"
#include "support/identical.hpp"
#include "support/reference_models.hpp"
#include "support/test_report.hpp"

using namespace grms;

int main()
{
    test::TestReport report("reference_finger_kicks");
    const grmh::Model model = test::reference_model("D Kurd", false, 48000.0);
    const grmh::Participation participation = grmh::calibration().participation;

    test::Identical kicks;
    for (std::size_t i = 0; i < model.fields().size(); ++i)
    {
        const grmh::FieldSound& field = model.sound().fields[i];
        const double mass = grmh::STEEL_DENSITY.value * grmh::SHELL_THICKNESS.value * field.area;
        for (std::size_t m = 0; m < field.modes.size(); ++m)
        {
            const FingerKicks::Table table =
                FingerKicks::of_mode(participation.of_mode(m), model.fields()[i].modes[m].frequency.value, mass);
            for (std::size_t v = 0; v < table.size(); ++v)
                kicks.compare(table[v], field.modes[m].strike_velocity[v]);
        }
    }
    kicks.expect(report, "every mode's kick at every MIDI velocity");
    return report.finish();
}
