// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
//
// Each network and helper of the hand pan against GRM Hand Pan v0.2.3, bit for bit, on its own: the loss law, the tone
// fields over the whole keyboard a hand pan can be tuned to, the mistuning, the places on a field and what a strike
// there gives each mode, the stereo layout, the names of the notes and the scales, and what the level meter reads.
#include <cstddef>
#include <string>
#include <vector>

#include "constants/handpan/scales.hpp"
#include "grm_hand_pan/constants/scales.hpp"
#include "grm_hand_pan/core/field_shapes.hpp"
#include "grm_hand_pan/core/handpan_networks.hpp"
#include "grm_hand_pan/core/layout.hpp"
#include "grm_hand_pan/core/mistuning.hpp"
#include "grm_hand_pan/core/mode_levels.hpp"
#include "grm_hand_pan/core/model.hpp"
#include "grm_hand_pan/core/note_names.hpp"
#include "grm_hand_pan/core/strike_placement.hpp"
#include "instruments/handpan/field_shapes.hpp"
#include "instruments/handpan/loss_law_network.hpp"
#include "instruments/handpan/mistuning.hpp"
#include "instruments/handpan/mode_level_meter.hpp"
#include "instruments/handpan/stereo_layout.hpp"
#include "instruments/handpan/strike_placement.hpp"
#include "instruments/handpan/tone_field_network.hpp"
#include "kit/note_names.hpp"
#include "support/handpan_comparison.hpp"
#include "support/identical.hpp"
#include "support/signals.hpp"
#include "support/test_report.hpp"

using namespace grms;
using namespace grms::handpan;

namespace
{
constexpr int LOWEST_NOTE = 36, HIGHEST_NOTE = 96; // C2-C7: past every scale a hand pan is tuned to

// a grid over the field and past its rim
std::vector<FieldPoint> places()
{
    std::vector<FieldPoint> grid;
    for (int i = -12; i <= 12; ++i)
        for (int j = -12; j <= 12; ++j)
            grid.push_back({i / 10.0, j / 10.0});
    grid.push_back(FieldShapes::octave_antinode());
    grid.push_back(FieldShapes::fifth_antinode());
    return grid;
}

void check_loss_law(test::TestReport& report)
{
    test::Identical same;
    const LossLaw& s = LossLawNetwork::shared();
    const grmh::LossLaw& r = grmh::loss_law();
    for (std::size_t m = 0; m < s.t60_at_reference.size(); ++m)
        test::compare(same, s.t60_at_reference[m], r.t60_at_reference[m]);
    same.compare(s.slope, r.slope);
    same.compare(s.slope_sigma, r.slope_sigma);
    same.compare(s.reference_frequency, r.reference_frequency);
    same.expect(report, "the loss law");
}

void check_tone_fields(test::TestReport& report)
{
    test::Identical same;
    std::vector<ToneField> fields;
    std::vector<grmh::ToneField> reference;
    for (int note = LOWEST_NOTE; note <= HIGHEST_NOTE; ++note)
    {
        same.compare(notes::frequency(note), grmh::Model::note_frequency(note));
        fields.push_back(ToneFieldNetwork::solve(notes::frequency(note)));
        reference.push_back(grmh::solve_tone_field(grmh::Model::note_frequency(note)));
        test::compare_field(same, fields.back(), reference.back());
    }
    same.expect(report, "the tone field of every note from C2 to C7");

    test::Identical mistuned;
    for (const double coupling_rate : {0.0, 1.0, 7.96, 40.0})
        mistuned.compare(Mistuning::spread(coupling_rate), grmh::mistuning_spread(coupling_rate));
    for (const unsigned seed : {1u, 2u, 7u, 1234u})
    {
        std::vector<ToneField> s = fields;
        std::vector<grmh::ToneField> r = reference;
        Mistuning::apply(s, seed, 0.01);
        grmh::apply_mistuning(r, seed, 0.01);
        for (std::size_t i = 0; i < s.size(); ++i)
            test::compare_field(mistuned, s[i], r[i]);
    }
    mistuned.expect(report, "the mistuning spread, and the mistuning of every field by four instruments");
}

void check_places(test::TestReport& report)
{
    test::Identical same;
    for (const FieldPoint p : places())
        for (std::size_t m = 0; m < FIELD_MODE_COUNT; ++m)
        {
            same.compare(FieldShapes::of_mode(m, p), grmh::FieldShapes::of_mode(m, {p.x, p.y}));
            same.compare(FieldShapes::at(p)[m], grmh::FieldShapes::of_mode(m, {p.x, p.y}));
            same.compare(StrikePlacement::mode_gain(m, p), grmh::StrikePlacement::mode_gain(m, {p.x, p.y}));
        }
    for (std::size_t m = 0; m < FIELD_MODE_COUNT; ++m)
        same.compare(FieldShapes::mass_shares()[m], grmh::FieldShapes::mass_shares()[m]);
    for (const auto& [s, r] : {std::pair{FieldShapes::octave_antinode(), grmh::FieldShapes::octave_antinode()},
                               std::pair{FieldShapes::fifth_antinode(), grmh::FieldShapes::fifth_antinode()}})
    {
        same.compare(s.x, r.x);
        same.compare(s.y, r.y);
    }
    same.expect(report, "the shapes, mass shares and strike gains of every mode, over a grid of places");
}

void check_layout(test::TestReport& report)
{
    test::Identical same;
    for (int ring = 1; ring <= MAX_FIELDS; ++ring)
        for (int k = 0; k < ring; ++k)
            same.compare(StereoLayout::ring_angle(k, ring), grmh::ring_angle(k, ring));
    for (int i = -10; i <= 10; ++i)
        for (const double width : {-0.5, 0.0, 0.3, 0.6, 1.0, 1.5})
        {
            double l = 0.0, r = 0.0, rl = 0.0, rr = 0.0;
            StereoLayout::gains(i / 10.0, width, l, r);
            grmh::stereo_gains(i / 10.0, width, rl, rr);
            same.compare(l, rl);
            same.compare(r, rr);
        }
    for (const Scale& scale : SCALES)
    {
        const std::vector<double> s = StereoLayout::positions(scale.notes());
        const std::vector<double> r = grmh::field_positions(scale.notes());
        for (std::size_t i = 0; i < s.size(); ++i)
            same.compare(s[i], r[i]);
    }
    same.expect(report, "the ring's angles, the stereo gains and the place of every field of every scale");
}

void check_notes(test::TestReport& report)
{
    bool names = true;
    for (int midi = 0; midi < 128; ++midi)
        names = names && notes::name_of_midi(midi) == grmh::name_of_midi(midi);
    for (const char* spelled : {"C-1", "Bb3", "F#4", "Eb4", "G9", "Ab3", "B4"})
        names = names && notes::written_name(spelled) == grmh::written_name(spelled) &&
                notes::midi_of_spelling(spelled) == grmh::midi_of_spelling(spelled) &&
                notes::midi_of_name(spelled) == grmh::midi_of_name(spelled);
    report.expect(names, "the name of every MIDI note, and the notes as the makers spell them");

    bool scales = SCALES.size() == grmh::SCALES.size();
    for (std::size_t i = 0; scales && i < SCALES.size(); ++i)
        scales = std::string(SCALES[i].name) == grmh::SCALES[i].name && SCALES[i].notes() == grmh::SCALES[i].notes();
    report.expect(scales, "every scale, its name and its notes");
}

void check_level_meter(test::TestReport& report)
{
    test::Identical same;
    const double rate = CALIBRATION_SAMPLE_RATE;
    for (const double f : {110.0, 146.83, 293.66, 440.0})
    {
        std::vector<float> signal =
            test::tones({{f, 0.5}, {2.01 * f, 0.1}, {2.98 * f, 0.05}, {8.2 * f, 0.01}}, rate, 1.2, 0.1);
        const std::vector<double> hiss = test::noise(signal.size(), 5);
        for (std::size_t n = 0; n < signal.size(); ++n)
            signal[n] += static_cast<float>(1e-3 * hiss[n]);
        const ModeLevels s = ModeLevelMeter::measure(signal, rate, f);
        const grmh::ModeLevels r = grmh::ModeLevelMeter::measure(signal, rate, f);
        same.compare(s.fundamental_frequency, r.fundamental_frequency);
        same.compare(s.octave, r.octave);
        same.compare(s.fifth, r.fifth);
        same.compare(s.untuned, r.untuned);
        same.compare(s.untuned_band_floor, r.untuned_band_floor);
        same.compare(s.attack, r.attack);
    }
    same.expect(report, "what the level meter reads of four tones and their overtones, in noise");
}
} // namespace

int main()
{
    test::TestReport report("reference_handpan_networks");
    check_loss_law(report);
    check_tone_fields(report);
    check_places(report);
    check_layout(report);
    check_notes(report);
    check_level_meter(report);
    return report.finish();
}
