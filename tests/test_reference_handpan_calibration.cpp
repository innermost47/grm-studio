// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// The calibration the build solves for the studio is GRM Hand Pan v0.2.3's, bit for bit: the participations, the
// coupling rate and the mistuning, each solved by its own tool from every recording. Then what it is solved from, on
// its own: the levels the model gives a recorded note, the measured sympathy, the onset of a coupled mode, the energy
// a strike gains. (v0.2.3's own probe solves the participation each time it is built, a minute: its side is rebuilt
// here from its parts, on the participation its build solved.)
#include <cmath>

#include "grm_hand_pan/core/instrument.hpp"
#include "grm_hand_pan/core/participation_network.hpp"
#include "grm_hand_pan/core/sympathy_network.hpp"
#include "instruments/handpan/handpan_instrument.hpp"
#include "instruments/handpan/participation_network.hpp"
#include "instruments/handpan/sympathy_network.hpp"
#include "instruments/handpan/sympathy_probe.hpp"
#include "solved_calibration.hpp"
#include "solved_handpan_calibration.hpp"
#include "support/handpan_comparison.hpp"
#include "support/identical.hpp"
#include "support/test_report.hpp"

using namespace grms;
using namespace grms::handpan;

namespace
{
void compare(test::Identical& same, const Measured& studio, const double (&reference)[2])
{
    same.compare(studio.value, reference[0]);
    same.compare(studio.spread, reference[1]);
}

void compare(test::Identical& same, const ModeLevels& s, const grmh::ModeLevels& r)
{
    same.compare(s.fundamental_frequency, r.fundamental_frequency);
    same.compare(s.octave, r.octave);
    same.compare(s.fifth, r.fifth);
    same.compare(s.untuned, r.untuned);
    same.compare(s.untuned_band_floor, r.untuned_band_floor);
    same.compare(s.attack, r.attack);
}

// v0.2.3's SympathyProbe::energy_gain, on a participation given
class ReferenceProbe
{
public:
    explicit ReferenceProbe(double spread)
    {
        const grmh::Calibration calibration{grmh::calibration().participation, 0.0, spread};
        grmh::Settings all, alone;
        all.notes.assign(grmh::D_KURD.begin(), grmh::D_KURD.end());
        alone.notes = {grmh::SYMPATHY_PROBE_NOTE};
        all_ = grmh::Model::solve(all, grmh::CALIBRATION_SAMPLE_RATE, calibration);
        alone_energy_ = energy(grmh::Model::solve(alone, grmh::CALIBRATION_SAMPLE_RATE, calibration).sound());
    }

    double energy_gain(double coupling_rate) const
    {
        grmh::SoundModel sound = all_.sound();
        grmh::find_couplings(all_.fields(), coupling_rate, grmh::CALIBRATION_SAMPLE_RATE, sound);
        return 10.0 * std::log10(energy(sound) / alone_energy_);
    }

private:
    static double energy(const grmh::SoundModel& sound)
    {
        return grmh::signal_energy(grmh::OfflineRenderer::render(
            sound, {{0.0, grmh::SYMPATHY_PROBE_NOTE, grmh::MIDI_VELOCITY_REFERENCE}}, grmh::SYMPATHY_LISTEN));
    }

    grmh::Model all_;
    double alone_energy_ = 0.0;
};
} // namespace

int main()
{
    test::TestReport report("reference_handpan_calibration");

    test::Identical solved;
    compare(solved, handpan::solved::OCTAVE, grmh::solved::OCTAVE);
    compare(solved, handpan::solved::FIFTH, grmh::solved::FIFTH);
    compare(solved, handpan::solved::UNTUNED, grmh::solved::UNTUNED);
    compare(solved, handpan::solved::CLICK, grmh::solved::CLICK);
    solved.compare(handpan::solved::COUPLING_RATE, grmh::solved::COUPLING_RATE);
    solved.compare(handpan::solved::MISTUNING_SPREAD, grmh::solved::MISTUNING_SPREAD);
    solved.expect(report, "the calibration solved at build time");

    test::Identical levels;
    const UnitLevels unit = ParticipationNetwork::unit_levels(RECORDED_NOTES[0]);
    const grmh::UnitLevels reference_unit = grmh::unit_participation_levels(grmh::RECORDED_NOTES[0]);
    compare(levels, unit.levels, reference_unit.levels);
    levels.compare(unit.attack_without_click, reference_unit.attack_without_click);
    levels.expect(report, "the levels the model gives a recorded note, with the finger's click and without");

    test::Identical sympathy;
    const grm::Measurement onset = SympathyNetwork::coupled_onset(), reference_onset = grmh::coupled_onset();
    sympathy.compare(onset.value, reference_onset.value);
    sympathy.compare(onset.sigma_dex, reference_onset.sigma_dex);
    sympathy.compare(SympathyNetwork::onset_coupling_rate(), grmh::onset_coupling_rate());
    sympathy.compare(SympathyNetwork::instrument_mistuning(), grmh::instrument_mistuning());
    test::compare(sympathy, SympathyNetwork::measured_gain_db(), grmh::measured_sympathy_gain_db());
    const SympathyProbe probe(HandpanInstrument::calibration().participation, SympathyNetwork::instrument_mistuning());
    const ReferenceProbe reference_probe(grmh::instrument_mistuning());
    for (const double g : {2.0, handpan::solved::COUPLING_RATE})
        sympathy.compare(probe.energy_gain(g), reference_probe.energy_gain(g));
    sympathy.expect(report, "the onset of a coupled mode, the measured sympathy and the energy a strike gains");
    return report.finish();
}
