// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// How strongly a strike at the sweet spot excites each kind of mode, solved from recorded notes [MUMT22]. A plate
// struck at the apex of its dome would hardly excite the modes whose nodal lines cross there [A15]; real fields, with
// their domes and elliptic outlines, do excite their octave and fifth, and hardly their untuned modes. The model
// renders each recorded note with every participation at 1 and measures it with the meter of the recordings: a mode's
// level scales with its participation, so the difference is one measurement of it, weighed with the spread from field
// to field [A15]. The finger's click is not solved here: at the reference strike the plate theory's click hardly
// reaches above what the modes put there as they start, so the recordings' attack cannot weigh it.
#pragma once

#include <cmath>
#include <map>
#include <stdexcept>
#include <string>

#include "constants/handpan/calibration.hpp"
#include "constants/handpan/recordings.hpp"
#include "grm.hpp"
#include "instruments/handpan/calibration_strike.hpp"
#include "instruments/handpan/handpan_model.hpp"
#include "instruments/handpan/mode_level_meter.hpp"
#include "kit/network.hpp"
#include "kit/note_names.hpp"
#include "models/handpan/calibration.hpp"
#include "models/handpan/recorded_note.hpp"
#include "models/handpan/unit_levels.hpp"

namespace grms::handpan
{
class ParticipationNetwork
{
public:
    // the participation solved once for the whole program (its inputs are recordings)
    static const Participation& shared()
    {
        static const Participation solved = solve();
        return solved;
    }

    // what the model gives a recorded note with every participation at 1, and its attack without the click
    static UnitLevels unit_levels(const RecordedNote& note)
    {
        Calibration silent_finger;
        silent_finger.participation.click = {0.0, 0.0};
        return {measure(note, Calibration{}), measure(note, silent_finger).attack};
    }

    static Participation solve()
    {
        grm::Network net;
        const char* kinds[3] = {"octave", "fifth", "untuned"};
        for (const char* kind : kinds)
            net.add_node(kind, 1.0);
        const double field_dex = FIELD_LEVEL_SPREAD_DB / 20.0; // an amplitude, in dex
        std::map<std::string, grm::Measurement> measured;
        for (const RecordedNote& r : RECORDED_NOTES)
        {
            const ModeLevels model = unit_levels(r).levels;
            // a mode's level scales with its participation: the recording over the model, as an amplitude ratio
            const double gaps[3] = {r.octave - model.octave, r.fifth - model.fifth, r.untuned - model.untuned};
            for (int k = 0; k < 3; ++k)
            {
                const std::string node = std::string(kinds[k]) + " of " + r.name;
                net.add_node(node, 1.0);
                net.add_log(node, {{node, 1}, {kinds[k], -1}}, 0.0, 1e-9);
                measured[node] = {std::pow(10.0, gaps[k] / 20.0), field_dex};
            }
        }
        // the notes share one participation per kind, each note a measurement of it: their relations are exact, the
        // spread is in the measurements
        const auto result = net.solve(measured);
        if (!result.converged)
            throw std::runtime_error("the participation network did not converge");
        return {network::measured(result, net, "octave"), network::measured(result, net, "fifth"),
                network::measured(result, net, "untuned")}; // the click keeps the plate theory's weight, 1
    }

private:
    static ModeLevels measure(const RecordedNote& note, const Calibration& calibration)
    {
        Settings settings;
        settings.notes = {note.note};
        const HandpanModel model = HandpanModel::solve(settings, CALIBRATION_SAMPLE_RATE, calibration);
        const std::vector<float> rendered = CalibrationStrike::render(model.sound(), note.note, 1.0);
        return ModeLevelMeter::measure(rendered, CALIBRATION_SAMPLE_RATE, notes::frequency(note.note));
    }
};
} // namespace grms::handpan
